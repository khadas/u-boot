// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

//declares from f_fastboot.c
#include <config.h>
#include <errno.h>
#include <malloc.h>
#include <linux/usb/ch9.h>
#include <linux/usb/gadget.h>
#include <linux/usb/composite.h>
#include <linux/compiler.h>
#include <version.h>
#include <g_dnl.h>
#include <asm/amlogic/arch/cpu.h>
#include <amlogic/partition_table.h>
#include <android_image.h>
#include <image.h>
#include <amlogic/cpu_id.h>
#include "../include/v3_tool_def.h"
#include <asm/amlogic/arch/efuse.h>
#include <asm/global_data.h>
#if defined(CONFIG_AML_ANTIROLLBACK) || defined(CONFIG_AML_AVB2_ANTIROLLBACK)
#include <amlogic/anti-rollback.h>
#endif

#ifdef CONFIG_USB_GADGET_DWC3
extern unsigned int _disintr;
#endif

DECLARE_GLOBAL_DATA_PTR;
static void cb_aml_media_write(struct usb_ep *ep, struct usb_request *req);
static void cb_aml_media_read(struct usb_ep *outep, struct usb_request *outreq);
static void cb_oem_cmd(struct usb_ep *ep, struct usb_request *req);

static const char *  const _def_norisk_cmd_list_[] = {
	"printenv", "help", "echo", "get_bootloaderversion", NULL
};

extern const char * const white_list_adnl_cmds[0] __attribute__((weak, alias("_def_norisk_cmd_list_")));

#define DNL_PROTOCOL_VERSION		"0.1"
#define FASTBOOT_INTERFACE_CLASS	0xff
#define FASTBOOT_INTERFACE_SUB_CLASS	0x42
#define FASTBOOT_INTERFACE_PROTOCOL	0x03

#define DEVICE_PRODUCT	"amlogic"
#define DEVICE_SERIAL	"1234567890"

/* The 64 defined bytes plus \0 */

static struct {
	int		hadDown;    //already downloaded to mem
	unsigned int    imgSize;      //size of dtb.img
} _memDtbImg[2];

struct f_fastboot {
	struct usb_function usb_function;

	/* IN/OUT EP's and corresponding requests */
	struct usb_ep *in_ep, *out_ep;
	struct usb_request *in_req, *out_req;
};

static inline struct f_fastboot *func_to_fastboot(struct usb_function *f)
{
	return container_of(f, struct f_fastboot, usb_function);
}

static struct f_fastboot *fastboot_func;

static struct usb_interface_descriptor interface_desc = {
	.bLength		= USB_DT_INTERFACE_SIZE,
	.bDescriptorType	= USB_DT_INTERFACE,
	.bInterfaceNumber	= 0x00,
	.bAlternateSetting	= 0x00,
	.bNumEndpoints		= 0x02,
	.bInterfaceClass	= FASTBOOT_INTERFACE_CLASS,
	.bInterfaceSubClass	= FASTBOOT_INTERFACE_SUB_CLASS,
	.bInterfaceProtocol	= FASTBOOT_INTERFACE_PROTOCOL,
};

static struct usb_endpoint_descriptor fs_ep_in = {
	.bLength            = USB_DT_ENDPOINT_SIZE,
	.bDescriptorType    = USB_DT_ENDPOINT,
	.bEndpointAddress   = USB_DIR_IN,
	.bmAttributes       = USB_ENDPOINT_XFER_BULK,
	.wMaxPacketSize     = cpu_to_le16(64),
};

static struct usb_endpoint_descriptor fs_ep_out = {
	.bLength		= USB_DT_ENDPOINT_SIZE,
	.bDescriptorType	= USB_DT_ENDPOINT,
	.bEndpointAddress	= USB_DIR_OUT,
	.bmAttributes		= USB_ENDPOINT_XFER_BULK,
	.wMaxPacketSize		= cpu_to_le16(64),
};

static struct usb_endpoint_descriptor hs_ep_in = {
	.bLength		= USB_DT_ENDPOINT_SIZE,
	.bDescriptorType	= USB_DT_ENDPOINT,
	.bEndpointAddress	= USB_DIR_IN,
	.bmAttributes		= USB_ENDPOINT_XFER_BULK,
	.wMaxPacketSize		= cpu_to_le16(512),
};

static struct usb_endpoint_descriptor hs_ep_out = {
	.bLength		= USB_DT_ENDPOINT_SIZE,
	.bDescriptorType	= USB_DT_ENDPOINT,
	.bEndpointAddress	= USB_DIR_OUT,
	.bmAttributes		= USB_ENDPOINT_XFER_BULK,
	.wMaxPacketSize		= cpu_to_le16(512),
};

static struct usb_descriptor_header *fb_fs_function[] = {
	(struct usb_descriptor_header *)&interface_desc,
	(struct usb_descriptor_header *)&fs_ep_in,
	(struct usb_descriptor_header *)&fs_ep_out,
	NULL,
};

static struct usb_descriptor_header *fb_hs_function[] = {
	(struct usb_descriptor_header *)&interface_desc,
	(struct usb_descriptor_header *)&hs_ep_in,
	(struct usb_descriptor_header *)&hs_ep_out,
	NULL,
};

static struct usb_endpoint_descriptor *
fb_ep_desc(struct usb_gadget *g, struct usb_endpoint_descriptor *fs,
	   struct usb_endpoint_descriptor *hs)
{
	if (gadget_is_dualspeed(g) && g->speed == USB_SPEED_HIGH)
		return hs;
	return fs;
}

/*
 * static strings, in UTF-8
 */
static const char fastboot_name[] = "Amlogic DNL";

static struct usb_string fastboot_string_defs[] = {
	[0].s = fastboot_name,
	{  }			/* end of list */
};

static struct usb_gadget_strings stringtab_fastboot = {
	.language	= 0x0409,	/* en-us */
	.strings	= fastboot_string_defs,
};

static struct usb_gadget_strings *fastboot_strings[] = {
	&stringtab_fastboot,
	NULL,
};

static void rx_handler_command(struct usb_ep *ep, struct usb_request *req);

#define _INFO_BUF_LEN (512 + 16)
static char response_str[_INFO_BUF_LEN/*RESPONSE_LEN + 1*/];

static void fastboot_fail(const char *s)
{
	memcpy(response_str, "FAIL", 5);
	if (s)
		strncat(response_str, s, RESPONSE_LEN - 4 - 1);
}

static void fastboot_okay(const char *s)
{
	memcpy(response_str, "OKAY", 5);
	if (s)
		strncat(response_str, s, RESPONSE_LEN - 4 - 1);
}

static void fastboot_busy(const char *s)
{
	strncpy(response_str, "INFO", 4 + 1);//add terminated 0
	if (s)
		strncat(response_str, s, RESPONSE_LEN - 4 - 1);
}

static int fastboot_is_busy(void)
{
	return !strncmp("INFO", response_str, strlen("INFO"));
}

//cb for bulk in_req->complete
static void fastboot_complete(struct usb_ep *ep, struct usb_request *req)
{
	int status = req->status;

	if (fastboot_is_busy() && fastboot_func) {
		struct usb_ep *out_ep = fastboot_func->out_ep;
		struct usb_request *out_req = fastboot_func->out_req;

		if (out_ep && out_req) {
			rx_handler_command(out_ep, out_req);
			return;
		} else {
			printf("fastboot_complete: out_ep or out_req is NULL");
			return;
		}
	}
	if (!status)
		return;
#ifdef CONFIG_USB_GADGET_DWC3
	if (status == -ESHUTDOWN)
		_disintr = 1;
#endif
	printf("status: %d ep '%s' trans: %d\n", status, ep->name, req->actual);
}

static int fastboot_bind(struct usb_configuration *c, struct usb_function *f)
{
	int id;
	struct usb_gadget *gadget = c->cdev->gadget;
	struct f_fastboot *f_fb = func_to_fastboot(f);

	/* DYNAMIC interface numbers assignments */
	id = usb_interface_id(c, f);
	if (id < 0)
		return id;

	interface_desc.bInterfaceNumber = id;

	id = usb_string_id(c->cdev);
	if (id < 0)
		return id;

	fastboot_string_defs[0].id = id;
	interface_desc.iInterface = id;

	f_fb->in_ep = usb_ep_autoconfig(gadget, &fs_ep_in);
	if (!f_fb->in_ep)
		return -ENODEV;

	f_fb->in_ep->driver_data = c->cdev;

	f_fb->out_ep = usb_ep_autoconfig(gadget, &fs_ep_out);
	if (!f_fb->out_ep)
		return -ENODEV;

	f_fb->out_ep->driver_data = c->cdev;

	f->descriptors = fb_fs_function;

	if (gadget_is_dualspeed(gadget)) {
		/* Assume endpoint addresses are the same for both speeds */
		hs_ep_in.bEndpointAddress = fs_ep_in.bEndpointAddress;
		hs_ep_out.bEndpointAddress = fs_ep_out.bEndpointAddress;
		/* copy HS descriptors */
		f->hs_descriptors = fb_hs_function;
	}

	return 0;
}

static void fastboot_unbind(struct usb_configuration *c, struct usb_function *f)
{
	memset(fastboot_func, 0, sizeof(*fastboot_func));
}

static void fastboot_disable(struct usb_function *f)
{
	struct f_fastboot *f_fb = func_to_fastboot(f);

	usb_ep_disable(f_fb->out_ep);
	usb_ep_disable(f_fb->in_ep);

	if (f_fb->out_req) {
		usb_ep_free_request(f_fb->out_ep, f_fb->out_req);
		f_fb->out_req = NULL;
	}
	if (f_fb->in_req) {
		usb_ep_free_request(f_fb->in_ep, f_fb->in_req);
		f_fb->in_req = NULL;
	}
}

#define EP_CMD_LEN_MAX 256
static char EP_CMD_BUF[EP_CMD_LEN_MAX * 2];
static struct usb_request *fastboot_start_ep(struct usb_ep *ep)
{
	struct usb_request *req;
	const char *epname = ep->name;
	int isBulkOut = 0;

	req = usb_ep_alloc_request(ep, 0);
	if (!req)
		return NULL;

	// isBulkOut = strnlen(epname, 12) == strlen("ep1out");
	isBulkOut = !strncmp(epname, "ep1out", 6) || !strncmp(epname, "ep2out", 6);
	FB_DBG("start_ep: %s\n", epname);
	/*req->length = EP_BUFFER_SIZE;*/
	/*req->buf = isBulkOut ? (char*)V3_DOWNLOAD_EP_OUT : (char*)V3_DOWNLOAD_EP_IN;*/
	req->buf = isBulkOut ? &EP_CMD_BUF[0] : &EP_CMD_BUF[EP_CMD_LEN_MAX];
	req->length = EP_CMD_LEN_MAX;
	FB_DBG("start %s EP, [%p]\n", isBulkOut ? "OUT" : "IN", req->buf);

	memset(req->buf, 0, req->length);
	return req;
}

extern unsigned int adnl_enum_timeout;
extern unsigned int adnl_identify_timeout;

static int fastboot_set_alt(struct usb_function *f,
			    unsigned int interface, unsigned int alt)
{
	int ret;
	struct usb_composite_dev *cdev = f->config->cdev;
	struct usb_gadget *gadget = cdev->gadget;
	struct f_fastboot *f_fb = func_to_fastboot(f);
	const struct usb_endpoint_descriptor *d;

	debug("%s: func: %s intf: %d alt: %d\n",
	      __func__, f->name, interface, alt);

	/* make sure we don't enable the ep twice */
	d = fb_ep_desc(gadget, &fs_ep_out, &hs_ep_out);
	ret = usb_ep_enable(f_fb->out_ep, d);
	if (ret) {
		puts("failed to enable out ep\n");
		return ret;
	}

	f_fb->out_req = fastboot_start_ep(f_fb->out_ep);
	if (!f_fb->out_req) {
		puts("failed to alloc out req\n");
		ret = -EINVAL;
		goto err;
	}
	f_fb->out_req->complete = rx_handler_command;

	d = fb_ep_desc(gadget, &fs_ep_in, &hs_ep_in);
	ret = usb_ep_enable(f_fb->in_ep, d);
	if (ret) {
		puts("failed to enable in ep\n");
		goto err;
	}

	f_fb->in_req = fastboot_start_ep(f_fb->in_ep);
	if (!f_fb->in_req) {
		puts("failed alloc req in\n");
		ret = -EINVAL;
		goto err;
	}
	f_fb->in_req->complete = fastboot_complete;

	ret = usb_ep_queue(f_fb->out_ep, f_fb->out_req, 0);
	if (ret)
		goto err;

	adnl_enum_timeout = 0;
	adnl_identify_timeout = get_timer(0);

	return 0;
err:
	fastboot_disable(f);
	return ret;
}

static int  fastboot_setup(struct usb_function *f,
			   const struct usb_ctrlrequest *ctrl)
{
	int value = -EOPNOTSUPP;
	struct f_fastboot *f_fb = func_to_fastboot(f);

	/* composite driver infrastructure handles everything; interface
	 * activation uses set_alt().
	 */
	if ((ctrl->bRequestType & USB_RECIP_MASK) == USB_RECIP_ENDPOINT &&
	    ctrl->bRequest == USB_REQ_CLEAR_FEATURE &&
	    ctrl->wValue == USB_ENDPOINT_HALT) {
		switch (ctrl->wIndex & 0xfe) {
		case USB_DIR_OUT:
			value = ctrl->wLength;
			usb_ep_clear_halt(f_fb->out_ep);
			break;

		case USB_DIR_IN:
			value = ctrl->wLength;
			usb_ep_clear_halt(f_fb->in_ep);
			break;
		default:
			printf("unknown usb_ctrlrequest\n");
			break;
		}
	}

	return value;
}

static int fastboot_add(struct usb_configuration *c)
{
	struct f_fastboot *f_fb = fastboot_func;
	int status;

	if (!f_fb) {
		f_fb = memalign(CONFIG_SYS_CACHELINE_SIZE, sizeof(*f_fb));
		if (!f_fb)
			return -ENOMEM;

		fastboot_func = f_fb;
		memset(f_fb, 0, sizeof(*f_fb));
	}

	f_fb->usb_function.name = "f_aml_dnl";
	/*f_fb->usb_function.hs_descriptors = fb_runtime_descs;*/
	f_fb->usb_function.bind = fastboot_bind;
	f_fb->usb_function.unbind = fastboot_unbind;
	f_fb->usb_function.set_alt = fastboot_set_alt;
	f_fb->usb_function.disable = fastboot_disable;
	f_fb->usb_function.strings = fastboot_strings;
	f_fb->usb_function.setup = fastboot_setup;

	status = usb_add_function(c, &f_fb->usb_function);
	if (status) {
		FB_WRN("fail in usb_add_function\n");
		free(f_fb);
	}

	return status;
}
DECLARE_GADGET_BIND_CALLBACK(usb_dnl_amlogic, fastboot_add);

static int fastboot_tx_write(const char *buffer, unsigned int buffer_size)
{
	struct usb_request *in_req = fastboot_func->in_req;
	int ret;

	memcpy(in_req->buf, buffer, buffer_size);
	in_req->length = buffer_size;
	ret = usb_ep_queue(fastboot_func->in_ep, in_req, 0);
	if (ret)
		printf("Error %d on queue\n", ret);
	return 0;
}

static int fastboot_tx_write_str(const char *buffer)
{
	return fastboot_tx_write(buffer, strlen(buffer));
}

static void compl_do_reset(struct usb_ep *ep, struct usb_request *req)
{
#ifndef CONFIG_USB_GADGET_CRG
#ifndef CONFIG_USB_GADGET_DWC3
	f_dwc_otg_pullup(0);//disconnect before reboot/plugin to enhance pc compatibility
#endif
#endif
	udelay(2 * 1000 * 1000);
	do_reset(NULL, 0, 0, NULL);
}

static void compl_do_reboot_bootloader(struct usb_ep *ep, struct usb_request *req)
{
	run_command("reboot bootloader", 0);
}

static void compl_do_reboot_bl1usb(struct usb_ep *ep, struct usb_request *req)
{
#ifndef CONFIG_USB_GADGET_CRG
#ifndef CONFIG_USB_GADGET_DWC3
	f_dwc_otg_pullup(0);//disconnect before reboot/plugin to enhance pc compatibility
#endif
#endif
	udelay(2 * 1000 * 1000);
	optimus_erase_bootloader("usb");//skip to bl1 usb rom driver

#ifdef CONFIG_AML_REBOOT
	run_command("reboot", 0);
	udelay(2 * 1000 * 1000);
#endif//#ifdef CONFIG_AML_REBOOT
	printf("call reset as reboot not work\n");//should not be reach here
	do_reset(NULL, 0, 0, NULL);//call reset if reboot undefined
}

static void cb_reboot(struct usb_ep *ep, struct usb_request *req)
{
	char *cmd = req->buf;
	void (*do_after_bulk_in)(struct usb_ep*, struct usb_request*) = NULL;

	printf("cmd reboot %s\n", cmd);
	strsep(&cmd, "-");
	if (!cmd) {
		do_after_bulk_in = compl_do_reset;
	} else if (!strcmp("bootloader", cmd)) {
		do_after_bulk_in = compl_do_reboot_bootloader;
	} else if (!strcmp("romusb", cmd)) {
		do_after_bulk_in = compl_do_reboot_bl1usb;
	} else {
		fastboot_fail("unsupported reboot cmd");
		fastboot_tx_write_str(response_str);
		return;
	}

	printf("reboot subcmd %s\n", cmd);
	fastboot_func->in_req->complete = do_after_bulk_in;
	fastboot_tx_write_str("OKAY");
}

static int strcmp_l1(const char *s1, const char *s2)
{
	if (!s1 || !s2)
		return -1;
	return strncmp(s1, s2, strlen(s1));
}

static const char * const getvar_list[] = {
	"version", "serialno", "product", "erase-block-size", "secure",
};

static const char * const getvar_list_ab[] = {
	"version", "serialno", "product", "erase-block-size",
	"secure", "slot-count", "slot-suffixes", "current-slot",
};

static void cb_getvar(struct usb_ep *ep, struct usb_request *req)
{
	char *cmd = req->buf;
	char cmd_buf[RESPONSE_LEN];
	char *response = response_str;
	size_t chars_left;
	int replyLen = 0;

	strcpy(response, "OKAY");
	chars_left = sizeof(response_str) - strlen(response) - 1;

	memcpy(cmd_buf, cmd, strnlen(cmd, RESPONSE_LEN - 1) + 1);
	cmd = cmd_buf;
	strsep(&cmd, ":");
	printf("getvar: %s\n", cmd);
	if (!cmd) {
		FBS_ERR(response, "FAILmissing var\n");
		fastboot_tx_write_str(response);
		return;
	}
	if (!strncmp(cmd, "all", 3)) {
		static int cmdIndex;
		int getvar_num;

		if (has_boot_slot == 1) {
			memcpy(cmd, getvar_list_ab[cmdIndex], RESPONSE_LEN);
			getvar_num = ARRAY_SIZE(getvar_list_ab);
		} else {
			memcpy(cmd, getvar_list[cmdIndex], RESPONSE_LEN);//only support no-arg cmd
			getvar_num = ARRAY_SIZE(getvar_list);
		}
		printf("getvar_num: %d\n", getvar_num);
		if (++cmdIndex >= getvar_num)
			cmdIndex = 0;
		else
			fastboot_busy(NULL);
		FB_MSG("all cmd:%s\n", cmd);
		strncat(response, cmd, chars_left);
		strncat(response, ":", 1);
		chars_left -= strlen(cmd) + 1;
	}

	if (!strcmp_l1("version", cmd)) {
		strncat(response, DNL_PROTOCOL_VERSION, chars_left);
	} else if (!strcmp_l1("bootloader-version", cmd)) {
		strncat(response, U_BOOT_VERSION, chars_left);
	} else if (!strcmp_l1("burnsteps", cmd)) {
		unsigned int *steps = (unsigned int *)(response + 4);

		FB_DBG("SYSCTRL_STICKY_REG2 addr 0x%x\n", P_PREG_STICKY_REG2);
		*steps = readl(P_PREG_STICKY_REG2);
		fastboot_tx_write(response, 4 + sizeof(unsigned int));
		return;
	} else if (!strcmp_l1("identify", cmd)) {
		const int identify_len = 8;
		char fwVer[] = {5, 0, 0, 16, 0, 0, 0, 0};
		cpu_id_t cpuid = get_cpu_id();

		if (cpuid.family_id >= MESON_CPU_MAJOR_ID_SC2)
			fwVer[0] = 6;
		memcpy(response + 4, fwVer, identify_len);
		replyLen = 4 + identify_len;
		adnl_identify_timeout = 0;
	} else if (!strcmp_l1("secureboot", cmd)) {
		unsigned int secureboot = 0;
#ifdef CONFIG_EFUSE
		secureboot = IS_FEAT_BOOT_VERIFY() ? 1 : 0;
#else
		FB_MSG("Configure efuse not enabled\n");
#endif//#ifdef CONFIG_EFUSE
		memcpy(response + 4, &secureboot, sizeof(unsigned int));
		replyLen = 4 + sizeof(unsigned int);
	} else if (!strcmp_l1("serialno", cmd)) {
		extern const char  *get_usid_string(void);
		const char *usid = get_usid_string();

		if (usid)
			strncat(response, usid, chars_left);
		else
			strncat(response, DEVICE_SERIAL, chars_left);
	} else if (!strcmp_l1("soctype", cmd)) {
		cpu_id_t cpuid = get_cpu_id();

		*(unsigned int *)(response + 4) = cpuid.family_id;
		*(unsigned int *)(response + 8) = cpuid.chip_rev;
		FB_DBG("soctype 0x%08x, %08x\n", cpuid.family_id, cpuid.chip_rev);
		replyLen = 4 + 8;
	} else if (!strcmp_l1("product", cmd)) {
		char *s1 = DEVICE_PRODUCT;

		strncat(response, s1, chars_left);
	} else if (!strcmp_l1("slot-count", cmd)) {
		strncat(response, "2", chars_left);
	} else if (!strcmp_l1("erase-block-size", cmd)) {
		strncat(response, "2000", chars_left);
	} else {
		FB_ERR("unknown variable: %s\n", cmd);
		strcpy(response, "FAILVariable not implemented");
	}

	replyLen = replyLen ? replyLen : strlen(response) + 1; //+1 means plus '\0'
	fastboot_tx_write(response, replyLen);
}

static void cb_devices(struct usb_ep *ep, struct usb_request *req)
{
	char response[RESPONSE_LEN];
	char *cmd = req->buf;

	printf("cmd is %s\n", cmd);

	strcpy(response, "AMLOGIC");

	fastboot_tx_write_str(response);
}

struct cmd_dispatch_info {
	char *cmd;
	void (*cb)(struct usb_ep *ep, struct usb_request *req);
};

static const struct cmd_dispatch_info cmd_dispatch_info[] = {
	{
		.cmd = "reboot",
		.cb = cb_reboot,
	}, {
		.cmd = "getvar:",
		.cb = cb_getvar,
	}, {
		.cmd = "devices",
		.cb = cb_devices,
	}, {
		.cmd = "reboot-bootloader",
		.cb = cb_reboot,
	}, {
		.cmd = "mwrite",
		.cb = cb_aml_media_write,
	}, {
		.cmd = "mread",
		.cb  = cb_aml_media_read,
	}, {
		.cmd = "oem",
		.cb  = cb_oem_cmd,
	}
};

//cb for out_req->complete
static void rx_handler_command(struct usb_ep *ep, struct usb_request *req)
{
	char *cmdbuf = req->buf;
	void (*func_cb)(struct usb_ep *ep, struct usb_request *req) = NULL;
	int i;

	for (i = 0; i < ARRAY_SIZE(cmd_dispatch_info); i++) {
		if (!strcmp_l1(cmd_dispatch_info[i].cmd, cmdbuf)) {
			func_cb = cmd_dispatch_info[i].cb;
			break;
		}
	}

	if (!func_cb) {
		FB_MSG("unknown cmd: %s,%ld, %d\n", cmdbuf, (unsigned long)strlen(cmdbuf), req->actual);
		fastboot_tx_write_str("FAILunknown command");
	} else {
		if (req->actual < req->length) {
			u8 *buf = (u8 *)req->buf;

			buf[req->actual] = 0;
			func_cb(ep, req);
		} else {
			FB_ERR("buffer overflow\n");
			fastboot_tx_write_str("FAILbuffer overflow");
		}
	}

	if (req->status == 0 && !fastboot_is_busy()) {
		//*cmdbuf = '\0';//may destroy dma rx
		req->actual = 0;
		usb_ep_queue(ep, req, 0);
	}
}

//following extended amlogic commands
//
char *fb_response_str = &response_str[4];

enum {
	MWRITE_DATA_CHECK_ALG_NONE  = 0, //not need check sum
	MWRITE_DATA_CHECK_ALG_ADDSUM,
	MWRITE_DATA_CHECK_ALG_CRC32,
};

static struct {
	unsigned int totalBytes;
	unsigned int transferredBytes; //transferredBytes <= totalBytes
	unsigned int dataCheckAlg;
	void *priv;//now for backup req->buf
} _mwriteInfo = {0}, _mread_inf = {0};

static UsbDownInf *_p_usb_down_inf;
static UsbUpInf *_p_usb_up_inf;

static void rx_handler_mwrite(struct usb_ep *ep, struct usb_request *req)
{
	const unsigned int transfer_size = req->actual;
	char *dataBuf = _p_usb_down_inf->dataBuf;
	int ret = 0;

	if (req->status != 0) {
#ifdef CONFIG_USB_GADGET_DWC3
		_disintr = 1;
#endif
		printf("Bad status: %d\n", req->status);
		return;
	}

	_mwriteInfo.transferredBytes += transfer_size;

	/* Check if transfer is done */
	if (_mwriteInfo.transferredBytes == _mwriteInfo.totalBytes &&
	    _mwriteInfo.dataCheckAlg > MWRITE_DATA_CHECK_ALG_NONE) {
		req->length = 4;//rx addsum
		req->buf   += transfer_size;//remove copy
		if ((uintptr_t)req->buf & 7)//address not align 8
			req->buf = (char *)((((uintptr_t)req->buf + 7) >> 3) << 3);
	} else if (_mwriteInfo.transferredBytes >= _mwriteInfo.totalBytes) {
		fastboot_okay(NULL);
		response_str[4] = 0;
#ifndef CONFIG_USB_GADGET_CRG
		//forward to hold on long-time wait and not need use driver api directly
		fastboot_tx_write_str(response_str);//response_str will update following
#endif//
		if (_mwriteInfo.dataCheckAlg == MWRITE_DATA_CHECK_ALG_ADDSUM) {
			const unsigned int dataLen = _mwriteInfo.totalBytes;
			const unsigned int gensum = add_sum(dataBuf, dataLen);
			const unsigned int orisum =
				*(unsigned int *)(((uintptr_t)(dataBuf + dataLen + 7) >> 3) << 3);

			if (gensum != orisum) {
				FB_MSG("dataLen 0x%x, origsum 0x%x, 0x%x\n",
				       dataLen, orisum, _mwriteInfo.transferredBytes);
				FBS_ERR(response_str,
					"FAIL;gensum(0x%x) != origsum(0x%x)", gensum, orisum);
				ret = -__LINE__;
			}
		}
		if (!ret)
			ret = v3tool_buffman_data_complete_download(_p_usb_down_inf);
		ret ? fastboot_fail(NULL) : fastboot_okay(NULL);
		fastboot_tx_write_str(response_str);//just update tx buffer
		FB_DBG("mwrite 0x%x bytes [%s]\n", _mwriteInfo.transferredBytes,
		       ret ? "FAILED" : "OK");

		req->complete = rx_handler_command;//mwrite ended and return to receive command
		req->length = EP_CMD_LEN_MAX;
		if (_mwriteInfo.priv)
			req->buf = (char *)_mwriteInfo.priv;

	} else {
		const unsigned int left_len = _mwriteInfo.totalBytes - _mwriteInfo.transferredBytes;

		req->length = DWC_BLK_LEN(left_len);
		req->buf   += transfer_size;//remove copy
	}

	req->actual = 0;
	usb_ep_queue(ep, req, 0);
}

//[fastboot mwrite:verify=addsum]
static void cb_aml_media_write(struct usb_ep *ep, struct usb_request *req)
{
	char *cmd = req->buf;
	const char *field = NULL;
	int ret = -__LINE__;

	FB_DBG("cmd cb_mwrite[%s]\n", cmd);
	strsep(&cmd, ":");
	field = cmd;
	response_str[4] = 0;//clear for fastboot_tx_write_str

	//default attributes for mwrite
	_mwriteInfo.dataCheckAlg = MWRITE_DATA_CHECK_ALG_NONE;//default no transfer verify
	_mwriteInfo.transferredBytes = 0;
	for (strsep(&cmd, "="); cmd; ) {
		if (!strcmp(field, "verify")) {
			if (!strcmp("addsum", cmd)) {
				_mwriteInfo.dataCheckAlg = MWRITE_DATA_CHECK_ALG_ADDSUM;
			} else {
				/**endptr = '\0';*/
				FBS_ERR(_ACK, "unsupported dataCheckAlg %s", cmd);
				fastboot_fail(NULL);
				return;
			}
		} else {
			sprintf(response_str, "FAILunknown field[%s]\n", field);
			FB_ERR(response_str);
			goto _exit;
		}

		strsep(&cmd, ",");
		strsep(&cmd, "=");
	}

	ret = v3tool_buffman_next_download_info(&_p_usb_down_inf);
	if (ret || !_p_usb_down_inf) {
		FBS_ERR(_ACK, "Fail in buffman get, ret %d", ret);
		goto _exit;
	}
	if (!_p_usb_down_inf) {
		FBS_ERR(_ACK, "in get next img info");
		goto _exit;
	}
	_mwriteInfo.totalBytes = _p_usb_down_inf->dataSize;

	ret = 0;
_exit:
	if (ret) {
		fastboot_fail(NULL);
	} else if (!_p_usb_down_inf->dataSize) {
		fastboot_okay(NULL);
		FB_MSG("OK in Partition Image\n\n");
	} else {
		const unsigned int left_len = _mwriteInfo.totalBytes - _mwriteInfo.transferredBytes;

		sprintf(response_str, "DATAOUT0x%x:0x%llx",
			_p_usb_down_inf->dataSize, _p_usb_down_inf->fileOffset);
		req->complete = rx_handler_mwrite;//handle for download complete
		req->length = DWC_BLK_LEN(left_len);
		if (!_mwriteInfo.priv)
			_mwriteInfo.priv = req->buf;
		req->buf = _p_usb_down_inf->dataBuf;//to remove copy
	}
	fastboot_tx_write_str(response_str);
}

static int v3tool_bl33_setvar_burnsteps(const int argc, char *const argv[])
{
	unsigned long reg2 = simple_strtoul(argv[2], NULL, 0);

	if (argc != 3)
		FB_EXIT("err setvar argc %d\n", argc);
	writel((unsigned int)reg2, P_PREG_STICKY_REG2);
	return 0;
}

static int v3tool_bl33_setvar(const int argc, char *const argv[])
{
	const char *subcmd = argv[1];

	if (argc < 2)
		FB_EXIT("too few setvar argc %d\n", argc);
	if (!strcmp("burnsteps", subcmd))
		return v3tool_bl33_setvar_burnsteps(argc, argv);
	else
		FB_EXIT("unsupported setvar cmd[%s]\n", subcmd);
	return 0;
}

#if defined(CONFIG_EFUSE_OBJ_API) && defined(CONFIG_CMD_EFUSE)
extern efuse_obj_field_t efuse_field;
static int efuse_obj_status(const char *cmd, char *replyBuf, const int bufLen)
{
	int i = 0;
	int ret = 0;

	ret = run_command(cmd, 0);
	if (ret) {
		snprintf(replyBuf, bufLen, "FAIL ret %d %s\n", ret, cmd);
		FB_ERR(replyBuf); return -__LINE__;
	}
	memset(replyBuf, 0, bufLen);
	for (i = 0; i < efuse_field.size; ++i) {
		const int bufId = i * 2;

		if (bufId >= bufLen - 1)  {
			FB_MSG("too long efuse obj data sz %d\n", efuse_field.size);
			break;
		}
		sprintf(replyBuf + bufId, "%02x", efuse_field.data[i]);
	}
	FB_MSG("obj cmd ok, ret %s\n", replyBuf);
	return 0;
}
#endif//#ifdef CONFIG_EFUSE_OBJ_API

//forward declare for cb_oem_cmd
static int _mwrite_cmd_parser(const int argc, char *argv[], char *ack);
static int _verify_partition_img(const int argc, char *argv[], char *ack);
static int _mread_cmd_parser(const int argc, char *argv[], char *ack);
int __weak sheader_need(void) { FB_WRN("sheader_need undefined\n"); return 0; }

static void cb_oem_cmd(struct usb_ep *ep, struct usb_request *req)
{
	int ret = 0;
	char tmp[RESPONSE_LEN + 1];
	char *cmd = req->buf;
	char *ack = response_str + 5;
	char *cmd_buf = tmp;
	int argc = 33;
	char *argv[CONFIG_SYS_MAXARGS + 1];

	ack[0] = '\0';//set err for which buf not setted
	memcpy(cmd_buf, cmd, strnlen(cmd, RESPONSE_LEN) + 1);//+1 to terminate str
	strsep(&cmd_buf, " ");
	response_str[4] = 0;

	if (!cmd_buf) {
		fastboot_fail("oem no cmd");
		FB_ERR("%s\n", response_str);
		return;
	}
	printf("OEM cmd[%s]\n", cmd_buf);
	argc = cli_simple_parse_line(cmd_buf, argv);
	if (argc == 0) {
		fastboot_fail("oem no command at all");
		FB_ERR("%s\n", response_str);
		return;
	}

	if (!strcmp("mwrite", argv[0])) {
		ret = _mwrite_cmd_parser(argc, argv, ack);
	} else if (!strcmp("verify", argv[0])) {
		ret = _verify_partition_img(argc, argv, ack);
		if (fastboot_is_busy()) {
			fastboot_tx_write_str(response_str);
			return;
		}
	} else if (!strcmp("mread", argv[0])) {
		FB_MSG("IS_FEAT_BOOT_VERIFY 0x%x\n", IS_FEAT_BOOT_VERIFY());
		ret = _mread_cmd_parser(argc, argv, ack);
	} else if (!strcmp("key", argv[0])) {
		if (IS_ENABLED(CONFIG_V3_KEY_BURNING_SUPPORT)) {
			ret = v2_key_command(argc, argv, ack);
		} else {
			FB_MSG("CONFIG_V3_KEY_BURNING_SUPPORT not enabled\n");
			ret = 1;
		}
	} else if (!strcmp("disk_initial", argv[0])) {
		int toErase = argc > 1 ? simple_strtoul(argv[1], NULL, 0) : 0;
		int dtbImgSz = (_memDtbImg[0].hadDown == 0x1b8e) ? _memDtbImg[0].imgSize : 0;
		int gptImgSz = (_memDtbImg[1].hadDown == 0x1b8e) ? _memDtbImg[1].imgSize : 0;

		ret = v3tool_storage_init(toErase, dtbImgSz, gptImgSz);
#if defined(CONFIG_AML_ANTIROLLBACK) || defined(CONFIG_AML_AVB2_ANTIROLLBACK)
		if (!ret && toErase > 0) {
			if (is_avb_arb_available()) {
				avb_unlock();
				ret = !avb_lock();
				if (ret)
					printf("lock failed!\n");
				else
					printf("lock success!\n");
				if (!ret) {
					printf("env lock default\n");
					run_command("env default lock; printenv lock", 0);
				}
			}
		}
#endif
	} else if (!strcmp("save_setting", argv[0])) {
		if (IS_ENABLED(CONFIG_CMD_SAVEENV) && !IS_ENABLED(CONFIG_ENV_IS_NOWHERE)) {
			env_set("firstboot", "1");
			env_set("default_env", "1");
			ret = run_command("store rsv erase env", 0);
			ret = run_command("saveenv", 0);
			/* Select eMMC before acknowledging USB burning completion. */
			if (!ret && IS_ENABLED(CONFIG_TARGET_KHADAS_VIM5)) {
				ret = run_command("kbi bootmode w emmc", 0);
				if (ret)
					FBS_ERR(ack, "failed to set eMMC boot mode, ret %d", ret);
				else
					FB_MSG("USB burning complete, boot mode set to eMMC\n");
			}
		} else {
			FB_MSG("saveenv not implemented\n");
			ret = 0;
		}
	} else if (!strcmp("setvar", argv[0])) {
		ret = v3tool_bl33_setvar(argc, argv);
	} else if (!strcmp("sheader_need", argv[0])) {
		ret = sheader_need() ? 0 : ret;
#if defined(CONFIG_EFUSE_OBJ_API) && defined(CONFIG_CMD_EFUSE)
	} else if (!strcmp("efuse_obj", argv[0])) {
		char *_cmd = tmp;

		memcpy(_cmd, cmd, RESPONSE_LEN + 1);
		strsep(&_cmd, " ");
		ret = efuse_obj_status(_cmd, ack, RESPONSE_LEN - 4);
#endif//#ifdef CONFIG_EFUSE_OBJ_API
	} else if (!strcmp("env_get", argv[0])) {
		const char *_val = NULL;
		ulong _lenv = 0;

		ret = __LINE__;
		if (argc < 2 || argc > 3) {
			FBS_ERR(ack, "env_get need 1 or 2 para\n");
		} else {
			_val = env_get(argv[1]);
			if (_val) {
				strncpy(ack, _val, RESPONSE_LEN - 4);
				_lenv = strnlen(_val, 8 << 10);
				if (strncmp(argv[1], "_env_var_", 9)) {
					env_set_hex("_env_var_len", _lenv);
					env_set_hex("_env_var_addr", (ulong)_val);
				}
				if (argc > 2) {
					env_set("_tgt_", argv[2]);
					run_command("echo cp.b ${_env_var_addr} ${_tgt_} ${_env_var_len}", 0);
					run_command("cp.b ${_env_var_addr} ${_tgt_} ${_env_var_len}", 0);
				}
				ret = 0;
			} else {
				FBS_ERR(ack, "env %s not exist", argv[1]);
			}
		}
	} else if (!strcmp("env_set", argv[0])) {
		const char *k_env = argv[1];
		char *v_env = argv[2];
		const char *l_env = argv[3];
		ulong pv_env = 0;
		int env_len = 0;

		do {
			if (argc < 2 || argc > 4) {
				FBS_ERR(ack, "invalid argc %d", argc);
				ret = __LINE__; break;
			}
			if (argc > 3) {
				FB_MSG("setenv from mem\n");
				if (v_env[0] == '$') {
					pv_env = env_get_hex(&v_env[1], 0);
					if (!pv_env) {
						FBS_ERR(ack, "invalid addr env %s", &v_env[1]);
						ret = __LINE__; break;
					}
				} else if (v_env[0] == '0' && v_env[1] == 'x') {
					pv_env = simple_strtoul(v_env, NULL, 16);
				}
				FB_MSG("env var addr 0x%lx\n", pv_env);
				v_env = (char *)pv_env;
				env_len = simple_strtoul(l_env, NULL, 0);
				FB_MSG("env len 0x%x\n", env_len);
				v_env[env_len] = 0;
			}
			env_set(k_env, v_env);
		} while (0);

	} else {
		char *p = NULL;
		int white_list_cmd = 1;

		strsep(&cmd, " ");
		p = cmd; strsep(&p, ";"); //only allow one command to execute
		if (IS_FEAT_BOOT_VERIFY()) {
			const char **p_cmd_list = (const char **)white_list_adnl_cmds;

			white_list_cmd = 0;
			for (const char *acmd = *p_cmd_list; acmd; acmd = *++p_cmd_list) {
				FB_DBG("acmd %s\n", acmd);
				if (strcmp(argv[0], acmd))
					continue;
				white_list_cmd = 1; break;
			}
			if (!white_list_cmd) {
				FBS_ERR(ack, "cmd %s not in secure boot white list", argv[0]);
				ret = __LINE__;
			}
		}
		if (white_list_cmd) {
			ret = run_command(cmd, 0);
			if (ret)
				FBS_ERR(ack, "fail in cmd,ret %d", ret);
		}
	}

	ret ? fastboot_fail(ack) : fastboot_okay(ack);
	fastboot_tx_write_str(response_str);
	FB_MSG("response[%d][%s]\n", ret, response_str);
}

const char *_img_fmt[] = {"normal", "sparse", "ubifs"};
const char *_mediatype[] = {"store", "mem", "key", "mmc"};

static int _verify_partition_img(const int argc, char *argv[], char *ack)
{
	int ret = -__LINE__;
	const char *vry_alg = argv[1];
	const char *orig_sum_s = argv[2];
	unsigned char gensum[SHA1_SUM_LEN];
	char gensum_s[SHA1_SUM_LEN * 2 + 1];

	if (argc < 3) {
		FBS_ERR(ack, "argc(%d) < 3 invalid\n", argc);
		return -__LINE__;
	}
	ret = strcmp(vry_alg, "sha1sum");
	if (ret) {
		FBS_ERR(ack, "vry_alg[%s] unsupported\n", vry_alg);
		return -__LINE__;
	}
	if (strnlen(orig_sum_s, 48) != 40) {
		FBS_ERR(ack, "err vrySum in len for vry_alg[%s]\n", vry_alg);
		return -__LINE__;
	}
	ret = v3tool_buffman_img_verify_sha1sum(gensum);
	if (v3tool_media_is_busy())
		return 0;
	if (ret) {
		FB_ERR("Fail in gen sha1sum,ret=%d", ret);
		return -__LINE__;
	}
	ret = optimus_hex_data_2_ascii_str(gensum, SHA1_SUM_LEN, gensum_s, ARRAY_SIZE(gensum_s));
	if (ret) {
		FBS_ERR(ack, "Fail in pass hex to str,ret %d", ret);
		return -__LINE__;
	}
	ret = strncmp(gensum_s, orig_sum_s, 40);
	if (ret) {
		FBS_ERR(ack, "gensum[%s] NOT match, origsum[%s]", gensum_s, orig_sum_s);
		return -__LINE__;
	}
	FB_MSG("Verify finish and successful!\n");
	return 0;
}

//[mwrite] $imgSize $img_fmt $mediaType $partition <$part_offset>
static int _mwrite_cmd_parser(const int argc, char *argv[], char *ack)
{
	int i = 0, ret = 0;
	const s64 imgSize = simple_strtoull(argv[1], NULL, 0);
	const char *img_fmt  = argv[2];
	const char *media = argv[3];
	const char *partition = argv[4];
	const s64 part_off = argc > 5 ? simple_strtoull(argv[5], NULL, 0) : 0;
	ImgTransPara imgTransPara;
	ImgDownloadPara *imgDownloadPara = &imgTransPara.download;
	ImgCommonPara *cmn_inf      = &imgDownloadPara->commonInf;
	int mediaType = -1;
	int img_fmt_t = -1;

	if (argc < 5) {
		sprintf(ack, "argc(%d) too few for mwrite", argc);
		FB_ERR("%s\n", ack);
		return -__LINE__;
	}
	memset(&imgTransPara, 0, sizeof(imgTransPara));
	for (; i < ARRAY_SIZE(_img_fmt); ++i) {
		if (!strcmp(_img_fmt[i], img_fmt))
			img_fmt_t = V3TOOL_PART_IMG_FMT_RAW + i;
	}
	if (img_fmt_t == -1) {
		FBS_ERR(ack, "illegal img_fmt %s", img_fmt);
		return -__LINE__;
	}
	for (i = 0; i < ARRAY_SIZE(_mediatype); ++i) {
		if (strcmp(_mediatype[i], media))
			continue;
		mediaType = V3TOOL_MEDIA_TYPE_STORE + i;
		break;
	}
	if (mediaType == -1) {
		FBS_ERR(ack, "unsupported media %s", media);
		return -__LINE__;
	}

	imgDownloadPara->imgFmt  = img_fmt_t;
	cmn_inf->imgSzTotal = imgSize;
	cmn_inf->mediaType = mediaType;
	cmn_inf->partStartOff = part_off;
	memcpy(cmn_inf->partName, partition, V3_PART_NAME_LEN);
	switch (mediaType) {
	case V3TOOL_MEDIA_TYPE_MEM: {
		if (!strcmp("dtb", partition)) {
			cmn_inf->partStartOff += V3_DTB_LOAD_ADDR;
			_memDtbImg[0].hadDown  = 0x1b8e;
			_memDtbImg[0].imgSize  = imgSize;
		} else if (!strcmp("sheader", partition)) {
			cmn_inf->partStartOff += V3_PAYLOAD_LOAD_ADDR;
		} else if (!strcmp("gpt", partition)) {
			_memDtbImg[1].hadDown  = 0x1b8e;
			_memDtbImg[1].imgSize  = imgSize;
			cmn_inf->partStartOff += V3_GPT_LOAD_ADDR;
		} else {
			if (IS_FEAT_BOOT_VERIFY()) {
				FBS_ERR(ack, "partition memory not allowed if secure boot en\n");
				return -__LINE__;
			}
			cmn_inf->partStartOff += simple_strtoull(partition, NULL, 0);
		}
		FB_MSG("mem base %llx\n", cmn_inf->partStartOff);
	} break;
	case V3TOOL_MEDIA_TYPE_STORE:
	case V3TOOL_MEDIA_TYPE_MMC:
		break;
	case V3TOOL_MEDIA_TYPE_UNIFYKEY: {
		if (imgSize >= _UNIFYKEY_MAX_SZ) {
			FBS_ERR(ack, "key sz 0x%llx too large\n", imgSize);
			return -__LINE__;
		}
	} break;
	default:
		FBS_ERR(ack, "unsupported media %s", media);
		return -__LINE__;
	}
	ret = v3tool_buffman_img_init(&imgTransPara, 1);
	if (ret) {
		FB_ERR("Fail in buffman init, ret %d\n", ret);
		return -__LINE__;
	}
	printf("Flash 0x%08llx Bytes %s img to %s:%s at off 0x%llx\n",
	       imgSize, img_fmt, media, partition, part_off);
	env_set_hex("mwrite_size", imgSize);

	return ret;
}

//[mread] $imgSize $img_fmt $mediaType $partition <$part_offset>
static int _mread_cmd_parser(const int argc, char *argv[], char *ack)
{
	int i = 0, ret = 0;
	const s64 imgSize = simple_strtoull(argv[1], NULL, 0);
	const char *img_fmt  = argv[2];
	const char *media = argv[3];
	const char *partition = argv[4];
	const s64 part_off = argc > 5 ? simple_strtoull(argv[5], NULL, 0) : 0;
	int img_fmt_t = -1;
	int mediaType = -1;

	if (argc < 5) {
		sprintf(ack, "argc(%d) too few for mwrite", argc);
		FB_ERR("%s\n", ack);
		return -__LINE__;
	}
	ImgTransPara imgTransPara;
	ImgUploadPara *upload_para = &imgTransPara.upload;
	ImgCommonPara *cmn_inf     = &upload_para->commonInf;

	memset(&imgTransPara, 0, sizeof(imgTransPara));
	for (; i < ARRAY_SIZE(_img_fmt); ++i) {
		if (!strcmp(_img_fmt[i], img_fmt))
			img_fmt_t = V3TOOL_PART_IMG_FMT_RAW + i;
	}
	if (img_fmt_t == -1) {
		FBS_ERR(ack, "illegal img_fmt %s", img_fmt);
		return -__LINE__;
	}
	if (img_fmt_t != V3TOOL_PART_IMG_FMT_RAW) {
		FBS_ERR(ack, "oops, only support normal fmt in upload mode");
		return -__LINE__;
	}
	for (i = 0; i < ARRAY_SIZE(_mediatype); ++i) {
		if (strcmp(_mediatype[i], media))
			continue;
		mediaType = V3TOOL_MEDIA_TYPE_STORE + i;
		break;
	}
	if (mediaType == -1) {
		FBS_ERR(ack, "unsupported media %s", media);
		return -__LINE__;
	}
	if (mediaType != V3TOOL_MEDIA_TYPE_UNIFYKEY && IS_FEAT_BOOT_VERIFY()) {
		FBS_ERR(ack, "upload not allowed as secure boot enabled\n");
		return -__LINE__;
	}

	cmn_inf->imgSzTotal = imgSize;
	cmn_inf->mediaType = mediaType;
	cmn_inf->partStartOff = part_off;
	switch (mediaType) {
	case V3TOOL_MEDIA_TYPE_MEM: {
		cmn_inf->partStartOff += simple_strtoull(partition, NULL, 0);
		FB_MSG("partStartOff 0x%llx\n", cmn_inf->partStartOff);
	} break;
	case V3TOOL_MEDIA_TYPE_STORE:
	case V3TOOL_MEDIA_TYPE_UNIFYKEY:
	case V3TOOL_MEDIA_TYPE_MMC: {
		memcpy(cmn_inf->partName, partition, V3_PART_NAME_LEN);
	} break;
	default:
		FBS_ERR(ack, "unsupported media %s", media);
		return -__LINE__;
	}
	ret = v3tool_buffman_img_init(&imgTransPara, 0);
	if (ret) {
		FB_ERR("Fail in buffman init, ret %d\n", ret);
		return -__LINE__;
	}

	return ret;
}

static void tx_handler_mread(struct usb_ep *inep, struct usb_request *inreq)
{
	const unsigned int transfer_size = inreq->actual;

	if (inreq->status != 0) {
		printf("in req Bad status: %d\n", inreq->status);
		return;
	}
	if (fastboot_func->in_req != inreq) {
		FB_ERR("exception, bogus req\n");
		return;
	}
	_mread_inf.transferredBytes += transfer_size;

	/* Check if transfer is done */
	if (_mread_inf.transferredBytes >= _mread_inf.totalBytes) {
		FB_DBG("mread 0x%x bytes end\n", _mread_inf.transferredBytes);

		inreq->complete = fastboot_complete;//mwrite ended and return to receive command
		inreq->length = EP_BUFFER_SIZE;
		if (_mread_inf.priv)
			inreq->buf  = (char *)_mread_inf.priv;
		//should return to rx next command
		v3tool_buffman_data_complete_upload(_p_usb_up_inf);
	} else {
		const unsigned int left_len = _mread_inf.totalBytes - _mread_inf.transferredBytes;

		inreq->length = DWC_BLK_LEN(left_len);
		inreq->buf   += transfer_size;//remove copy
		inreq->actual = 0;
		usb_ep_queue(inep, inreq, 0);
	}
}

enum {
	MREAD_STATUS_REQUEST = 0xee,
	MREAD_STATUS_UPLOAD,
	MREAD_STATUS_FINISH,
};

//[fastboot mread boot.img.dump]
void cb_aml_media_read(struct usb_ep *outep, struct usb_request *outreq)
{
	char cmdbuf[64];
	int ret = -__LINE__;
	int sta_mread = 0;
	const char *field = NULL;
	char *cmd = &cmdbuf[0];

	strlcpy(cmdbuf, outreq->buf, sizeof(cmdbuf));
	FB_DBG("cmd cb_mread[%s]\n", cmd);
	strsep(&cmd, ":");
	//default attributes for mwrite
	_mwriteInfo.dataCheckAlg = MWRITE_DATA_CHECK_ALG_NONE;//default no transfer verify
	_mwriteInfo.transferredBytes = 0;

	field = cmd;
	strsep(&cmd, "=");
	/*const s64 val = simple_strtoull(cmd, &endptr, 0);*/
	if (!strcmp(field, "status")) {
		if (!strcmp("request", cmd)) {
			sta_mread = MREAD_STATUS_REQUEST;
		} else if (!strcmp("upload", cmd)) {
			sta_mread = MREAD_STATUS_UPLOAD;
		} else if (!strcmp("finish", cmd)) {
			sta_mread = MREAD_STATUS_FINISH;
		} else {
			FBS_ERR(_ACK, "unsupported mread status %s", cmd);
			fastboot_fail(NULL);
			return;
		}
	}

	switch (sta_mread) {
		case MREAD_STATUS_REQUEST: { //default attributes for mwrite
			_mread_inf.transferredBytes = 0;
			_mread_inf.totalBytes = 0;

			ret = v3tool_buffman_next_upload_info(&_p_usb_up_inf);
			if (ret || !_p_usb_up_inf) {
				FBS_ERR(_ACK, "Fail in buffman get, ret %d", ret);
				fastboot_fail(NULL);
				fastboot_tx_write_str(response_str);
				return;
			}
			if (_p_usb_up_inf->dataSize == 0) {
				fastboot_okay(NULL); response_str[4] = 0;//NULL terminated
				FB_MSG("OKAY in Upload Data\n\n");
			} else {
				_mread_inf.totalBytes = _p_usb_up_inf->dataSize;
				sprintf(response_str, "DATAIN0x%x", _p_usb_up_inf->dataSize);
			}
			fastboot_tx_write(response_str,
					  strnlen(response_str, RESPONSE_LEN) + 1);//add '\0'
			FB_DBG("_p_usb_up_inf %p,sz %d\n", _p_usb_up_inf->dataBuf,
			       _mread_inf.totalBytes);
		} break;
		case MREAD_STATUS_UPLOAD: {
			struct usb_ep *inep = fastboot_func->in_ep;
			struct usb_request *inreq = fastboot_func->in_req;
			const unsigned int left_len =
				_mread_inf.totalBytes - _mread_inf.transferredBytes;

			inreq->complete = tx_handler_mread;//handle for download complete
			inreq->length = DWC_BLK_LEN(left_len);
			if (!_mread_inf.priv)
				_mread_inf.priv = inreq->buf;//backup command buf
			inreq->buf = _p_usb_up_inf->dataBuf;//to remove copy
			FB_DBG("upload buf=%p, left_len 0x%x, req len 0x%x\n",
			       inreq->buf, left_len, inreq->length);
			ret = usb_ep_queue(inep, inreq, 0);
			if (ret)
				FB_ERR("Error %d on queue\n", ret);
		} break;
		case MREAD_STATUS_FINISH: {
			const int upload_ok = _mread_inf.totalBytes == _mread_inf.transferredBytes;
			const char *ack = upload_ok ? "OKAY" : "FAIL";

			fastboot_tx_write_str(ack);
		} break;//just return
	}
}

