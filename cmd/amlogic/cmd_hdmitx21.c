// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <command.h>
#include <env.h>
#include <malloc.h>
#include <asm/byteorder.h>
#include <amlogic/clk_measure.h>
#include <amlogic/media/vout/hdmitx21/hdmitx.h>
#include <amlogic/media/vout/hdmitx_common.h>
#include <linux/delay.h>
#include <image.h>
#include <amlogic/media/dv/dolby_vision.h>
#include <linux/libfdt_env.h>
#include <amlogic/media/vout/dsc.h>
#include <amlogic/media/vout/aml_vinfo.h>
#include <linux/arm-smccc.h>
#include <linux/compat.h>
#include <amlogic/edid-decode.h>
#include "../../drivers/amlogic/media/vout/hdmitx/hdmitx_common/hdmitx_check_valid.h"
#include "../../drivers/amlogic/media/vout/hdmitx/hdmitx_common/hdmitx_policy_setting.h"
#include "../../drivers/amlogic/media/vout/hdmitx/hdmitx_common/hdmitx_compliance.h"
#ifdef CONFIG_AML_VOUT
#include <amlogic/media/vout/aml_vout.h>
#endif

#define msleep(i) udelay((i) * 1000)
#define EDID_RETRY_WAITTIME 500
static unsigned char edid_raw_buf[512] = {0};

/*
 * there may be outputmode/2/3 when in multi-display case,
 * sel_hdmimode is used to save the selected hdmi mode
 */
static char sel_hdmimode[MESON_MODE_LEN] = {0};

static void dump_full_edid(const unsigned char *buf)
{
	int i;
	int blk_no;

	if (!buf)
		return;
	blk_no = buf[126] + 1;
	if (blk_no > 4)
		blk_no = 4;

	if (blk_no == 2)
		if (buf[128 + 4] == 0xe2 && buf[128 + 5] == 0x78)
			blk_no = buf[128 + 6] + 1;
	if (blk_no > EDID_MAX_BLOCK)
		blk_no = EDID_MAX_BLOCK;

	printf("dump EDID rawdata\n");
	printf("  ");
	for (i = 0; i < blk_no * EDID_BLK_SIZE; i++)
		printf("%02x", buf[i]);
	printf("\n");
}

static int do_edid(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	int st;
	unsigned char count = 0;
	char *bestmode;
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	char *lcd_exist = NULL;

	if (!hdev || !hdev->hwop.read_edid || !hdev->hwop.get_hpd_state)
		return CMD_RET_FAILURE;

	if (!hdev->hwop.get_hpd_state()) {
		printf("HDMI HPD low, no need decode EDID\n");
		return CMD_RET_FAILURE;
	}

read_edid:
	memset(edid_raw_buf, 0, sizeof(edid_raw_buf));
	st = hdev->hwop.read_edid(edid_raw_buf);
	if (!st) {
		printf("edid read failed\n");
		return CMD_RET_FAILURE;
	}

	st = parse_edid(edid_raw_buf, st, count);
	if (st == -EDID_ERR_RETRY) {
		printf("hdmitx: read edid fails.. retry..\n");
		mdelay(EDID_RETRY_WAITTIME);
		count++;
		goto read_edid;
	}
	if (st == -EDID_ERR_NO_VALID_EDID)
		return CMD_RET_FAILURE;

	/* select best resolution */
	bestmode = select_best_resolution();
	env_set("hdmimode", bestmode);
	lcd_exist = env_get("lcd_exist");
	if (0) {//(0 == strcmp(lcd_exist, "1")) {
		// LCD exist,HDMI is outputmode2
		env_set("outputmode2", env_get("hdmimode"));
	} else {
//		env_set("outputmode", env_get("hdmimode"));
		env_set("outputmode2", "");
	}

	return CMD_RET_SUCCESS;
}

static int do_rx_det(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	unsigned char st = 0;
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	memset(edid_raw_buf, 0, ARRAY_SIZE(edid_raw_buf));

	/*
	 * read edid raw data
	 * current only support read 1 byte edid data
	 */
	st = hdev->hwop.read_edid(edid_raw_buf);

	if (st) {
		if (edid_raw_buf[250] == 0xfb && edid_raw_buf[251] == 0x0c) {
			printf("RX is FBC\n");

			/* set outputmode ENV */
			switch (edid_raw_buf[252] & 0x0f) {
			case 0x0:
				run_command("setenv outputmode 1080p50hz", 0);
				break;
			case 0x1:
				run_command("setenv outputmode 2160p50hz420", 0);
				break;
			case 0x2:
				run_command("setenv outputmode 1080p50hz44410bit", 0);
				break;
			case 0x3:
				run_command("setenv outputmode 2160p50hz42010bit", 0);
				break;
			case 0x4:
				run_command("setenv outputmode 2160p50hz42210bit", 0);
				break;
			case 0x5:
				run_command("setenv outputmode 2160p50hz", 0);
				break;
			default:
				run_command("setenv outputmode 1080p50hz", 0);
				break;
			}

			/* et RX 3D Info */
			switch ((edid_raw_buf[252] >> 4) & 0x0f) {
			case 0x00:
				run_command("setenv rx_3d_info 0", 0);
				break;
			case 0x01:
				run_command("setenv rx_3d_info 1", 0);
				break;
			case 0x02:
				run_command("setenv rx_3d_info 2", 0);
				break;
			case 0x03:
				run_command("setenv rx_3d_info 3", 0);
				break;
			case 0x04:
				run_command("setenv rx_3d_info 4", 0);
				break;
			default:
				break;
			}

			switch (edid_raw_buf[253]) {
			case 0x1:
				/*TODO*/
				break;
			case 0x2:
				/*TODO*/
				break;
			default:
				break;
			}
		}
	} else {
		printf("edid read failed\n");
	}

	return st;
}

static void save_default_720p(void)
{
	memcpy(sel_hdmimode, DEFAULT_HDMI_MODE, sizeof(DEFAULT_HDMI_MODE));
	if (is_valid_hdmi(env_get("connector0_type"))) {
		env_set("outputmode",	DEFAULT_HDMI_MODE);
	} else if (is_valid_hdmi(env_get("connector1_type"))) {
		env_set("outputmode2",	DEFAULT_HDMI_MODE);
	} else if (is_valid_hdmi(env_get("connector2_type"))) {
		env_set("outputmode3",	DEFAULT_HDMI_MODE);
	} else {
		pr_info("no config connectorX_type, save default 720p outputmode\n");
		env_set("outputmode",	DEFAULT_HDMI_MODE);
	}
	env_set("colorattribute", DEFAULT_COLOR_FORMAT);
}

static void hdmitx_mask_rx_info(struct hdmitx_dev *hdev)
{
	if (!hdev || !hdev->para)
		return;

	if (env_get("colorattribute"))
		hdmitx21_get_fmtpara(sel_hdmimode, env_get("colorattribute"));

	/*
	 * when current output color depth is 8bit, mask hdr capability
	 * refer to SWPL-44445 for more detail
	 */
	if (hdev->para->cd == COLORDEPTH_24B && !hdev->tx_common.hdr_8bit_en)
		memset(&hdev->RXCap.hdr_info, 0, sizeof(struct hdr_info));
	/* special tv 422,12bit not support hdr10 */
	if (hdmitx_find_vendor_shield_hdr(hdev->rawedid)) {
		if (hdev->para->cd == COLORDEPTH_24B &&
				hdev->para->cs == HDMI_COLORSPACE_YUV422) {
			pr_info("no hdr support, disable hdr\n");
			memset(&hdev->RXCap.hdr_info, 0, sizeof(struct hdr_info));
		}
	}
}

/*
 * env_get() may return null, so use below to check
 * if env0 and env1 are same, return 1; else return 0
 */
static bool hdmi_cmp_env(const char *env0, const char *env1)
{
	if (!env0 && !env1)
		return 1;
	if (!env0)
		return 0;
	if (!env1)
		return 0;
	if (strcmp(env0, env1))
		return 0;
	return 1;
}

#define HDMI_ENV_PARAM_MAX_LEN 32
static void check_hdmi_env_params(void)
{
	static char env_hdmimode[HDMI_ENV_PARAM_MAX_LEN];
	static char env_outputmode[HDMI_ENV_PARAM_MAX_LEN];
	static char env_colorattr[HDMI_ENV_PARAM_MAX_LEN];
	static char env_usercolorattr[HDMI_ENV_PARAM_MAX_LEN];
	char *tmpstr = NULL;

	/* if 4 hdmi environments are not changing, return */
	if ((hdmi_cmp_env(env_hdmimode, env_get("hdmimode"))) &&
		(hdmi_cmp_env(env_outputmode, env_get("outputmode"))) &&
		(hdmi_cmp_env(env_colorattr, env_get("colorattribute"))) &&
		(hdmi_cmp_env(env_usercolorattr, env_get("user_colorattribute"))))
		return;

	/* if changes, print and save those values */
	tmpstr = env_get("hdmimode");
	pr_info("hdmimode: %s\n", tmpstr ? tmpstr : "");
	memset(env_hdmimode, 0, HDMI_ENV_PARAM_MAX_LEN);
	if (tmpstr)
		strncpy(env_hdmimode, tmpstr, HDMI_ENV_PARAM_MAX_LEN - 1);

	tmpstr = env_get("outputmode");
	pr_info("outputmode: %s\n", tmpstr ? tmpstr : "");
	memset(env_outputmode, 0, HDMI_ENV_PARAM_MAX_LEN);
	if (tmpstr)
		strncpy(env_outputmode, tmpstr, HDMI_ENV_PARAM_MAX_LEN - 1);

	tmpstr = env_get("colorattribute");
	pr_info("colorattribute: %s\n", tmpstr ? tmpstr : "");
	memset(env_colorattr, 0, HDMI_ENV_PARAM_MAX_LEN);
	if (tmpstr)
		strncpy(env_colorattr, tmpstr, HDMI_ENV_PARAM_MAX_LEN - 1);

	tmpstr = env_get("user_colorattribute");
	pr_info("user_colorattribute: %s\n", tmpstr ? tmpstr : "");
	memset(env_usercolorattr, 0, HDMI_ENV_PARAM_MAX_LEN);
	if (tmpstr)
		strncpy(env_usercolorattr, tmpstr, HDMI_ENV_PARAM_MAX_LEN - 1);
}

static void save_hdmi_tfr_mode(void)
{
	const char *tfr_mode = NULL;
	const char *mode = NULL;
	const struct hdmi_timing *tfr_timing = NULL;
	const struct hdmi_timing *mode_timing = NULL;

	/*
	 * case1: hdmimode not none
	 *        if TV changed, hdmimode != outputmode
	 */
	tfr_mode = env_get("hdmimode");
	if (tfr_mode) {
		tfr_timing = hdmitx21_gettiming_from_name(tfr_mode);
		if (tfr_timing) {
			mode = env_get("outputmode");
			mode_timing= hdmitx21_gettiming_from_name(mode);
			if ((mode_timing->h_active < tfr_timing->h_active) &&
				(mode_timing->v_freq < tfr_timing->v_freq))
				env_set("tfr_mode", env_get("outputmode"));
			else
				env_set("tfr_mode", env_get("hdmimode"));
			pr_info("hdmitx: qms: save tfr mode %s from hdmimode\n", tfr_mode);
			return;
		}
	}

	/*
	 * case2: hdmimode as none, or NULL
	 */
	tfr_mode = env_get("outputmode");
	if (tfr_mode) {
		tfr_timing = hdmitx21_gettiming_from_name(tfr_mode);
		if (tfr_timing) {
			env_set("tfr_mode", tfr_mode);
			pr_info("hdmitx: qms: save tfr mode %s from outputmoe\n", tfr_mode);
			return;
		}
	}
	pr_info("hdmitx: qms: failed to save tfr mode\n");
}

/*
 * If environment qms_en is true, and RX supports QMS, and the
 * output mode is BRR then enable TX QMS
 */
static void qms_scene_pre_process(struct hdmitx_dev *hdev)
{
	bool env_qms_en = 0;
	bool rx_qms_cap = 0;
	enum hdmi_vic qms_brr_vic = HDMI_UNKNOWN;
	const struct hdmi_timing *tfr_timing = NULL;
	const struct hdmi_timing *brr_timing = NULL;
	char *color = NULL;
	const char *i_modes[3] = {
		"480i", "576i", "1080i",
	};
	char *mode;
	int i;
	char *reboot_mode = NULL;
	bool recovery_mode = 0;

	reboot_mode = env_get("reboot_mode");
	if (!reboot_mode) {
		recovery_mode = false;
	} else {
		if ((!strcmp(reboot_mode, "factory_reset")) || (!strcmp(reboot_mode, "update")))
			recovery_mode = true;
	}

	/* default as 0 */
	hdev->qms_en = 0;

	if (hdev->vic == HDMI_UNKNOWN)
		return;

	rx_qms_cap = hdev->RXCap.qms;

	/* save current hdmimode/outputmode is QMS/TFR mode */
	if (!rx_qms_cap)
		return;

	/* check uboot environment */
	/* recovery mode not support qms */
	if (env_get("qms_en") && (env_get_ulong("qms_en", 10, 0) == 1) && !recovery_mode)
		env_qms_en = 1;
	else
		return;

	/* if current mode is interlaced mode, then skip QMS */
	mode = env_get("outputmode");
	if (!mode)
		return;
	for (i = 0; i < 3; i++) {
		if (strstr(mode, i_modes[i]))
			return;
	}

	check_hdmi_env_params();

	save_hdmi_tfr_mode();

	mode = env_get("tfr_mode");
	if (!mode)
		return;
	tfr_timing = hdmitx21_gettiming_from_name(mode);
	qms_brr_vic = hdmitx_find_brr_vic(tfr_timing->vic);

	if (env_qms_en && rx_qms_cap && qms_brr_vic != HDMI_UNKNOWN)
		hdev->qms_en = 1;
	else
		return;
	/* check tfr is less than brr */
	mode = env_get("outputmode");
	brr_timing = hdmitx_mode_vic_to_hdmi_timing(qms_brr_vic);
	if (brr_timing->v_freq < tfr_timing->v_freq) {
		hdev->qms_en = 0;
		color = env_get("colorattribute");
		hdev->vic = tfr_timing->vic;
		mode = tfr_timing->sname ? tfr_timing->sname : tfr_timing->name;
		hdev->para = hdmitx21_get_fmtpara(mode, color);
		pr_info("hdmitx: qms: tfr %s larger than brr %s\n", env_get("tfr_mode"), mode);
		return;
	}

	pr_info("hdmitx: qms: env %d rx %d vic %d brr_vic %d\n",
		env_qms_en, rx_qms_cap, hdev->vic, qms_brr_vic);

	hdev->brr_vic = qms_brr_vic;
	/* reconfig the hdmi para */
	brr_timing = hdmitx_mode_vic_to_hdmi_timing(hdev->brr_vic);
	color = env_get("colorattribute");
	/* save brr_vic to vic without the environment */
	hdev->vic = hdev->brr_vic;
	mode = brr_timing->sname ? brr_timing->sname : brr_timing->name;
	hdev->para = hdmitx21_get_fmtpara(mode, color);
	check_hdmi_env_params();
}

static void qms_scene_post_process(struct hdmitx_dev *hdev)
{
	if (!hdev->qms_en)
		return;

	/* Init QMS parameter */
	vrr_init_qms_para(hdev);
	env_set("tfr_mode", NULL);
}

static int _do_output(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	const struct hdmi_timing *timing = NULL;
	struct hdmitx_dev *hdev = get_hdmitx21_device();

#ifdef CONFIG_PXP_EMULATOR
	hdmitx21_pxp_init(1);
#endif
	if (argc < 1)
		return cmd_usage(cmdtp);

	if (strcmp(argv[1], "list") == 0) {
		hdev->hwop.list_support_modes();
	} else if (strcmp(argv[1], "bist") == 0) {
		unsigned int mode = 0;

		if (strcmp(argv[2], "off") == 0)
			mode = 0;
		else if (strcmp(argv[2], "line") == 0)
			mode = 2;
		else if (strcmp(argv[2], "dot") == 0)
			mode = 3;
		else if (strcmp(argv[2], "coss") == 0)
			mode = 4;
		else if (strcmp(argv[2], "x") == 0)
			mode = 'x';
		else if (strcmp(argv[2], "X") == 0)
			mode = 'X';
		else if (strcmp(argv[2], "g") == 0)
			mode = 'g';
		else if (strcmp(argv[2], "G") == 0)
			mode = 'G';
		else if (strcmp(argv[2], "w") == 0)
			mode = 'w';
		else if (strcmp(argv[2], "W") == 0)
			mode = 'W';
		else
			mode = simple_strtoul(argv[2], NULL, 10);
		hdev->hwop.test_bist(mode);
	} else if (strcmp(argv[1], "prbs") == 0) {
		hdev->para->cs = HDMI_COLORSPACE_RGB;
		hdev->para->cd = COLORDEPTH_24B;
		hdev->vic = HDMI_16_1920x1080p60_16x9;
		hdmitx21_set(hdev);
		hdev->hwop.test_prbs();
	} else if (strncmp(argv[1], "div40", 5) == 0) {
		bool div40 = 0;

		if (argv[1][5] == '1')
			div40 = 1;
		hdev->hwop.set_div40(div40);
	} else { /* "output" */
		if (!hdev->pxp_mode) {
			if (!hdmitx_edid_check_data_valid(hdev->RXCap.edid_check, hdev->rawedid)) {
				/* in SWPL-34712: if EDID parsing error in kernel,
				 * only forcely output default mode(480p,RGB,8bit)
				 * in sysctl, not save the default mode to env.
				 * if uboot follow this rule, will cause issue OTT-19333:
				 * uboot read edid error and then output default mode,
				 * without save it mode env. if then kernel edid normal,
				 * sysctrl/kernel get mode from env, the actual output
				 * mode differs with outputmode env,it will
				 * cause display abnormal(such as stretch). so don't
				 * follow this rule in uboot, that's to say the actual
				 * output mode needs to stays with the outputmode env.
				 */
				printf("edid parsing ng, forcely output 720p, rgb,8bit\n");
				save_default_720p();
				hdev->vic = HDMI_4_1280x720p60_16x9;
				hdev->para =
					hdmitx21_get_fmtpara("720p60hz", "rgb,8bit");
				hdev->para->cs = HDMI_COLORSPACE_RGB;
				hdev->para->cd = COLORDEPTH_24B;
				hdmitx21_set(hdev);
				return CMD_RET_SUCCESS;
			}
		}
		if (!env_get("colorattribute"))
			env_set("colorattribute", "444,8bit");
		/* if QMS is enabled, no need to use argv[1] */
		if (!hdev->qms_en) {
			hdev->para = hdmitx21_get_fmtpara(argv[1], env_get("colorattribute"));
			hdev->vic = hdev->para->timing.vic;
		}
		if (hdev->vic == HDMI_0_UNKNOWN) {
			/* Not find VIC */
			printf("Not find '%s' mapped VIC\n", argv[1]);
			return CMD_RET_FAILURE;
		}
		if (strstr(argv[1], "hz420"))
			hdev->para->cs = HDMI_COLORSPACE_YUV420;
		/* S5 support over 6G, T7 not support */
		switch (hdev->vic) {
		case HDMI_96_3840x2160p50_16x9:
		case HDMI_97_3840x2160p60_16x9:
		case HDMI_101_4096x2160p50_256x135:
		case HDMI_102_4096x2160p60_256x135:
		case HDMI_106_3840x2160p50_64x27:
		case HDMI_107_3840x2160p60_64x27:
			if (hdev->chip_type != MESON_CPU_ID_S5) {
				if (hdev->para->cs == HDMI_COLORSPACE_RGB ||
				    hdev->para->cs == HDMI_COLORSPACE_YUV444) {
					if (hdev->para->cd != COLORDEPTH_24B) {
						printf("vic %d cs %d has no cd %d\n",
							hdev->vic,
							hdev->para->cs,
							hdev->para->cd);
						hdev->para->cd = COLORDEPTH_24B;
						printf("set cd as %d\n", COLORDEPTH_24B);
					}
				}
			}
			break;
		default:
			/*
			 * In Spec2.1 Table 7-34, v_active greater than or equal to 2160 and refresh
			 * rate greater than 30 will support y420
			 * Only the S5 will run this case, because 4k 50/60hz has already been
			 * filtered and only S5 support over 6G (4k 100/120hz)
			 */
			timing = hdmitx_mode_vic_to_hdmi_timing(hdev->vic);
			if (!timing)
				break;
			if (timing->v_active >= 2160 && timing->v_freq > 30000)
				break;
			if (timing->v_active >= 4320)
				break;
			if (hdev->para->cs == HDMI_COLORSPACE_YUV420) {
				printf("vic %d has no cs %d\n", hdev->vic,
					hdev->para->cs);
				hdev->para->cs = HDMI_COLORSPACE_YUV444;
				printf("set cs as %d\n", HDMI_COLORSPACE_YUV444);
			}
			break;
		}
		printf("set hdmitx VIC = %d CS = %d CD = %d\n",
			hdev->vic, hdev->para->cs, hdev->para->cd);
		/*
		 * currently, hdmi mode is always set, if
		 * mode set abort/exit, need to add return
		 * result of mode setting, so that vout
		 * driver will pass it to kernel, and do
		 * mode setting again when vout init in kernel
		 */
		qms_scene_pre_process(hdev);
		hdmitx21_set(hdev);
		/* for special LG TV, need send ake_init first */
		if (hdmitx_find_send_ake_init(hdev->rawedid))
			hdmitx21_send_ake_init();
		qms_scene_post_process(hdev);
		if (hdev->para->frl_rate && !hdev->flt_train_st) {
			/* FLT training failed, need go to tmds mode */
			printf("hdmitx frl training failed, set tmds mode\n");
			hdmitx_module_disable();
			hdev->frl_train_fail_flag = true;
			run_command("run init_display", 0);
		}
	}
	return CMD_RET_SUCCESS;
}

static int do_output(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	int ret;

	ret = _do_output(cmdtp, flag, argc, argv);
	hdmi_mode_frac_postprocess();
	return ret;
}

static int do_clkmsr(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	if (hdev->chip_type == MESON_CPU_ID_S5) {
		clk_msr(4);
		clk_msr(8);
		clk_msr(16);
		clk_msr(27);
		clk_msr(63);
		clk_msr(64);
		clk_msr(66);
		clk_msr(68);
		clk_msr(69);
		clk_msr(70);
		clk_msr(71);
		clk_msr(72);
		clk_msr(73);
		clk_msr(74);
		clk_msr(75);
		clk_msr(76);
		clk_msr(79);
		clk_msr(82);
		clk_msr(89);
		clk_msr(90);
		clk_msr(91);
		clk_msr(92);
		clk_msr(93);
		clk_msr(94);
		clk_msr(95);
		return CMD_RET_SUCCESS;
	} else if (hdev->chip_type == MESON_CPU_ID_A9) {
		clk_msr(49);
		clk_msr(50);
		clk_msr(51);
		clk_msr(52);
		clk_msr(53);
		clk_msr(59);
		clk_msr(61);
		clk_msr(76);
		clk_msr(77);
		clk_msr(78);
		clk_msr(80);
		clk_msr(82);
		clk_msr(83);
		clk_msr(84);
		return CMD_RET_SUCCESS;
 }
	clk_msr(51);
	clk_msr(59);
	clk_msr(61);
	clk_msr(76);
	clk_msr(77);
	clk_msr(78);
	clk_msr(80);
	clk_msr(81);
	clk_msr(82);
	clk_msr(83);
	clk_msr(219);
	clk_msr(220);
	clk_msr(221);
	clk_msr(222);
	return CMD_RET_SUCCESS;
}

static int do_blank(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	if (argc < 1)
		return cmd_usage(cmdtp);

	if (strcmp(argv[1], "1") == 0)
		hdev->hwop.output_blank(1);
	if (strcmp(argv[1], "0") == 0)
		hdev->hwop.output_blank(0);

	return CMD_RET_SUCCESS;
}

static int do_off(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	hdev->vic = HDMI_0_UNKNOWN;
	if (hdev->chip_type == MESON_CPU_ID_S5)
		hdmitx_module_disable();
	hdev->hwop.turn_off();
	printf("turn off hdmitx\n");
	return 1;
}

static int do_dump(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	hdev->hwop.dump_regs();
	return 1;
}

static int do_reg(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	unsigned long addr = 0;
	unsigned int data = 0;

	if (argc < 1)
		return cmd_usage(cmdtp);

	if (strncmp(argv[1], "rh", 2) == 0) {
		addr = strtoul(argv[1] + 2, NULL, 16);
		data = hdmitx21_rd_reg((unsigned int)addr);
		printf("rd[0x%lx] 0x%x\n", addr, data);
	}

	if (strncmp(argv[1], "wh", 2) == 0) {
		addr = strtoul(argv[1] + 2, NULL, 16);
		data = strtoul(argv[2], NULL, 16);
		hdmitx21_wr_reg(addr, data);
		printf("wr[0x%lx] 0x%x\n", addr, data);
	}

	return 1;
}

static int do_pbist(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	if (strcmp(argv[1], "1") == 0)
		hdmitx21_pbist_config(hdev, hdev->vic, 1);
	if (strcmp(argv[1], "0") == 0)
		hdmitx21_pbist_config(hdev, hdev->vic, 0);
	return 1;
}

static int do_clk_path_config(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	if (strcmp(argv[1], "1") == 0) {
		hdev->clk_analog_path = 1;
		pr_info("clk_analog_path = %d\n",  hdev->clk_analog_path);
	} if (strcmp(argv[1], "0") == 0) {
		hdev->clk_analog_path = 0;
		pr_info("clk_analog_path = %d\n",  hdev->clk_analog_path);
	}
	return 1;
}

static int get_rterm(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct arm_smccc_res res;
	u8 rterm_efuse;

	arm_smccc_smc(HDCPTX_IOOPR, HDMITX_GET_RTERM, 0, 0, 0, 0, 0, 0, &res);
	rterm_efuse = (unsigned int)((res.a0) & 0xffffffff);
	pr_info("rterm_efuse = %d\n", rterm_efuse);
	return 1;
}

static int do_debug(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	unsigned int enable_all = 0;
	int pkt_op = 0;
	unsigned int mov_val = 0;
	unsigned char pb[28] = {0x46, 0xD0, 0x00, 0x00, 0x00, 0x00, 0x46, 0xD0,
	0x00, 0x10, 0x21, 0xaa, 0x9b, 0x96, 0x19, 0xfc, 0x19, 0x75, 0xd5, 0x78,
	0x10, 0x21, 0xaa, 0x9b, 0x96, 0x19, 0xfc, 0x19};
	unsigned char hb[3] = {0x01, 0x02, 0x03};
	unsigned char enc_index;
	unsigned char clk_source_idx;
	int pixel_ivctx, line_ivctx;
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	if (argc < 1)
		return cmd_usage(cmdtp);

	if (strncmp(argv[1], "pkt", 3) == 0) {
		enable_all = strtoul(argv[1] + 3, NULL, 16);
		pkt_op = strtoul(argv[2], NULL, 16);
		mov_val = strtoul(argv[3], NULL, 10);
		pkt_send_position_change(enable_all, pkt_op, mov_val);
	} else if (strncmp(argv[1], "w_dhdr", 6) == 0 ) {
		hdmitx21_write_dhdr_sram();
	} else if (strncmp(argv[1], "r_dhdr", 6) == 0 ) {
		hdmitx21_read_dhdr_sram();
	} else if (strncmp(argv[1], "t_avi", 4) == 0 ) {
		printf("test send avi pkt\n");
		hdmi_avi_infoframe_rawset(hb, pb);
	} else if (strncmp(argv[1], "t_audio", 7) == 0 ) {
		printf("test send audio pkt\n");
		hdmi_audio_infoframe_rawset(hb, pb);
	} else if (strncmp(argv[1], "t_sbtm", 6) == 0 ) {
		printf("test send SBTM pkt\n");
		hdmitx21_send_sbtm_pkt();
	} else if (strncmp(argv[1], "vpfdet", 6) == 0 ) {
		hdmitx_dump_vpfdet();
	} else if (strncmp(argv[1], "clk_source_idx", 14) == 0 ) {
		clk_source_idx = strtoul(argv[2], NULL, 10);
		hdev->clk_source_idx = clk_source_idx;
		printf("select clk_source_idx: %d", hdev->clk_source_idx);
	} else if (strncmp(argv[1], "venc", 4) == 0 ) {
		enc_index = strtoul(argv[1] + 4, NULL, 16);
		hdev->enc_idx = enc_index;
		printf("select enc index: %d\n", hdev->enc_idx);
	} else if (strncmp(argv[1], "pix_capture", 11) == 0 ) {
		pixel_ivctx = strtoul(argv[2], NULL, 10);
		line_ivctx = strtoul(argv[3], NULL, 10);
		pr_info("pix_capture x:%d y:%d\n", pixel_ivctx, line_ivctx);
		pix_capture_dump(hdev, pixel_ivctx, line_ivctx);
	}

	return 1;
}

/*
 * step1, only select VIC which is supported in EDID
 * step2, check if VIC is supported by SOC hdmitx
 * step3, build format with basic mode/attr and check
 * if it's supported by EDID/hdmitx_cap
 */
static void disp_cap_show(struct hdmitx_dev *hdev)
{
	if (!hdev)
		return;

	struct rx_cap *prxcap = &hdev->RXCap;
	const struct hdmi_timing *timing = NULL;
	enum hdmi_vic vic;
	int i = 0;
	int vic_len = prxcap->VIC_count + VESA_MAX_TIMING;
	int *edid_vics = malloc(vic_len * sizeof(int));
	enum hdmi_vic prefer_vic = HDMI_0_UNKNOWN;

	if (!edid_vics)
		return;

	memset(edid_vics, 0, vic_len * sizeof(int));

	/*
	 * step1: only select VIC which is supported in EDID
	 * copy edid vic list
	 */
	if (prxcap->VIC_count > 0)
		memcpy(edid_vics, prxcap->VIC, sizeof(int) * prxcap->VIC_count);
	for (i = 0; i < VESA_MAX_TIMING && prxcap->vesa_timing[i]; i++)
		edid_vics[prxcap->VIC_count + i] = prxcap->vesa_timing[i];

	for (i = 0; i < vic_len; i++) {
		vic = edid_vics[i];
		if (vic == HDMI_0_UNKNOWN)
			continue;

		prefer_vic = hdmitx_get_prefer_vic(hdev, vic);
		/* if mode_best_vic is support by RX, try 16x9 first */
		if (prefer_vic != vic) {
			pr_info("%s: check prefer vic:%d exist, ignore [%d].\n",
				__func__, prefer_vic, vic);
			continue;
		}

		timing = hdmitx_mode_vic_to_hdmi_timing(vic);
		if (!timing) {
			/* HDMITX_ERROR("%s: unsupport vic [%d]\n", __func__, vic); */
			continue;
		}

		/* step2, check if VIC is supported by SOC hdmitx */
		if (hdmitx_common_validate_vic(&hdev->tx_common, vic) != 0) {
			/* HDMITX_ERROR("%s: vic[%d] over range.\n", __func__, vic); */
			continue;
		}

		/*
		 * step3, build format with basic mode/attr and check
		 * if it's supported by EDID/hdmitx_cap
		 */
		if (hdmitx_common_check_valid_para_of_vic(&hdev->tx_common, vic) != 0) {
			/* HDMITX_ERROR("%s: vic[%d] check fmt attr failed.\n", __func__, vic); */
			continue;
		}

		printf("  %s\n", timing->sname ? timing->sname : timing->name);

		if (vic == prxcap->native_vic)
			printf("*\n");
		else
			printf("\n");
	}

	printf("420_cap\n");
	for (i = 0; i < Y420_VIC_MAX_NUM; i++) {
		vic = prxcap->y420_vic[i];
		printf("420vic:%d\n", vic);
	}
	free(edid_vics);
}

static void vesa_cap_show(struct hdmitx_dev *hdev)
{
}

static void dc_cap_show(struct hdmitx_dev *hdev)
{
	struct rx_cap *prxcap = &hdev->RXCap;
	const struct dv_info *dv =  &prxcap->dv_info;
	const struct dv_info *dv2 = &prxcap->dv_info2;
	int i;

	/* DVI case, only rgb,8bit */
	if (prxcap->ieeeoui != HDMI_IEEE_OUI) {
		printf("rgb,8bit\n");
		return;
	}

	if (prxcap->dc_36bit_420)
		printf("420,12bit\n");
	if (prxcap->dc_30bit_420)
		printf("420,10bit\n");

	for (i = 0; i < Y420_VIC_MAX_NUM; i++) {
		if (prxcap->y420_vic[i]) {
			printf("420,8bit\n");
			break;
		}
	}

	if (prxcap->native_Mode & CAP_BIT5_YCBCR_444_MASK) {
		if (prxcap->dc_y444) {
			if (prxcap->dc_36bit || dv->sup_10b_12b_444 == 0x2 ||
			    dv2->sup_10b_12b_444 == 0x2)
				printf("444,12bit\n");
			if (prxcap->dc_30bit || dv->sup_10b_12b_444 == 0x1 ||
			    dv2->sup_10b_12b_444 == 0x1) {
				printf("444,10bit\n");
			}
		}
		printf("444,8bit\n");
	}
	/* y422, not check dc */
	if (prxcap->native_Mode & CAP_BIT4_YCBCR_422_MASK)
		printf("422,12bit\n");

	if (prxcap->dc_36bit || dv->sup_10b_12b_444 == 0x2 ||
	    dv2->sup_10b_12b_444 == 0x2)
		printf("rgb,12bit\n");
	if (prxcap->dc_30bit || dv->sup_10b_12b_444 == 0x1 ||
	    dv2->sup_10b_12b_444 == 0x1)
		printf("rgb,10bit\n");
	printf("rgb,8bit\n");
}

static void aud_cap_show(struct hdmitx_dev *hdev)
{
	struct rx_cap *prxcap = &hdev->RXCap;
	int i, j;
	struct dolby_vsadb_cap *cap = &prxcap->dolby_vsadb_cap;
	static const char * const aud_ct[] =  {
		"ReferToStreamHeader", "PCM", "AC-3", "MPEG1", "MP3",
		"MPEG2", "AAC", "DTS", "ATRAC",	"OneBitAudio",
		"Dolby_Digital+", "DTS-HD", "MAT", "DST", "WMA_Pro",
		"Reserved", NULL};
	static const char * const aud_sampling_frequency[] = {
		"ReferToStreamHeader", "32", "44.1", "48", "88.2", "96",
		"176.4", "192", NULL};
	const char * const aud_sample_size[] = {"ReferToStreamHeader",
		"16", "20", "24", NULL};

	printf("\naud_cap\n");
	printf("CodingType MaxChannels SamplingFreq SampleSize\n");
	for (i = 0; i < prxcap->AUD_count; i++) {
		if (prxcap->RxAudioCap[i].audio_format_code == CT_CXT) {
			if ((prxcap->RxAudioCap[i].cc3 >> 3) == 0xb) {
				printf("MPEG-H, 8ch, ");
				for (j = 0; j < 7; j++) {
					if (prxcap->RxAudioCap[i].freq_cc & (1 << j))
						printf("%s/", aud_sampling_frequency[j + 1]);
				}
				printf(" kHz\n");
			}
			continue;
		}
		printf("%s", aud_ct[prxcap->RxAudioCap[i].audio_format_code]);
		if (prxcap->RxAudioCap[i].audio_format_code == CT_DD_P &&
		    (prxcap->RxAudioCap[i].cc3 & 1))
			printf("/ATMOS");
		if (prxcap->RxAudioCap[i].audio_format_code != CT_CXT)
			printf(", %d ch, ", prxcap->RxAudioCap[i].channel_num_max + 1);
		for (j = 0; j < 7; j++) {
			if (prxcap->RxAudioCap[i].freq_cc & (1 << j))
				printf("%s/", aud_sampling_frequency[j + 1]);
		}
		printf(" kHz, ");
		switch (prxcap->RxAudioCap[i].audio_format_code) {
		case CT_PCM:
			for (j = 0; j < 3; j++) {
				if (prxcap->RxAudioCap[i].cc3 & (1 << j))
					printf("%s/", aud_sample_size[j + 1]);
			}
			printf(" bit\n");
			break;
		case CT_AC_3:
		case CT_MPEG1:
		case CT_MP3:
		case CT_MPEG2:
		case CT_AAC:
		case CT_DTS:
		case CT_ATRAC:
		case CT_ONE_BIT_AUDIO:
			printf("MaxBitRate %dkHz\n", prxcap->RxAudioCap[i].cc3 * 8);
			break;
		case CT_DD_P:
		case CT_DTS_HD:
		case CT_MAT:
		case CT_DST:
			printf("DepValue 0x%x\n", prxcap->RxAudioCap[i].cc3);
			break;
		case CT_WMA:
		default:
			break;
		}
	}

	if (cap->ieeeoui == DOVI_IEEEOUI) {
		/*
		 * Dolby Vendor Specific:
		 *  headphone_playback_only:0,
		 *  center_speaker:1,
		 *  surround_speaker:1,
		 *  height_speaker:1,
		 *  Ver:1.0,
		 *  MAT_PCM_48kHz_only:1,
		 *  e61146d0007001,
		 */
		printf("Dolby Vendor Specific:\n");
		if (cap->dolby_vsadb_ver == 0)
			printf("  Ver:1.0,\n");
		else
			printf("  Ver:Reversed,\n");
		printf("  center_speaker:%d,\n", cap->spk_center);
		printf("  surround_speaker:%d,\n", cap->spk_surround);
		printf("  height_speaker:%d,\n", cap->spk_height);
		printf("  headphone_playback_only:%d,\n", cap->headphone_only);
		printf("  MAT_PCM_48kHz_only:%d,\n", cap->mat_48k_pcm_only);

		printf("  ");
		for (i = 0; i < 7; i++)
			printf("%02x", cap->rawdata[i]);
		printf(",\n");
	}
}

static void hdr_cap_show(struct hdmitx_dev *hdev)
{
	int hdr10plugsupported = 0;
	struct hdr_info *hdr = &hdev->RXCap.hdr_info;
	const struct hdr10_plus_info *hdr10p = &hdev->RXCap.hdr_info.hdr10plus_info;

	printf("\nhdr_cap\n");
	if (hdr10p->ieeeoui == HDR10_PLUS_IEEE_OUI &&
		hdr10p->application_version != 0xFF)
		hdr10plugsupported = 1;
	printf("HDR10Plus Supported: %d\n", hdr10plugsupported);
	printf("HDR Static Metadata:\n");
	printf("    Supported EOTF:\n");
	printf("        Traditional SDR: %d\n", !!(hdr->hdr_support & HDR_SUP_EOTF_SDR));
	printf("        Traditional HDR: %d\n", !!(hdr->hdr_support & HDR_SUP_EOTF_HDR));
	printf("        SMPTE ST 2084: %d\n", !!(hdr->hdr_support & HDR_SUP_EOTF_SMPTE_ST_2084));
	printf("        Hybrid Log-Gamma: %d\n", !!(hdr->hdr_support & HDR_SUP_EOTF_HLG));
	printf("    Supported SMD type1: %d\n", hdr->static_metadata_type1);
	printf("    Luminance Data\n");
	printf("        Max: %d\n", hdr->lumi_max);
	printf("        Avg: %d\n", hdr->lumi_avg);
	printf("        Min: %d\n\n", hdr->lumi_min);
	printf("HDR Dynamic Metadata:");
}

static void _dv_cap_show(const struct dv_info *dv)
{
	int i;

	if (dv->ieeeoui != DV_IEEE_OUI || dv->block_flag != CORRECT) {
		printf("The Rx don't support DolbyVision\n");
		return;
	}
	printf("DolbyVision RX support list:\n");

	if (dv->ver == 0) {
		printf("VSVDB Version: V%d\n", dv->ver);
		printf("2160p%shz: 1\n", dv->sup_2160p60hz ? "60" : "30");
		printf("Support mode:\n");
		printf("  DV_RGB_444_8BIT\n");
		if (dv->sup_yuv422_12bit)
			printf("  DV_YCbCr_422_12BIT\n");
	}
	if (dv->ver == 1) {
		printf("VSVDB Version: V%d(%d-byte)\n", dv->ver, dv->length + 1);
		if (dv->length == 0xB) {
			printf("2160p%shz: 1\n", dv->sup_2160p60hz ? "60" : "30");
		printf("Support mode:\n");
		printf("  DV_RGB_444_8BIT\n");
		if (dv->sup_yuv422_12bit)
			printf("  DV_YCbCr_422_12BIT\n");
		if (dv->low_latency == 0x01)
			printf("  LL_YCbCr_422_12BIT\n");
		}

		if (dv->length == 0xE) {
			printf("2160p%shz: 1\n", dv->sup_2160p60hz ? "60" : "30");
			printf("Support mode:\n");
			printf("  DV_RGB_444_8BIT\n");
			if (dv->sup_yuv422_12bit)
				printf("  DV_YCbCr_422_12BIT\n");
		}
	}
	if (dv->ver == 2) {
		printf("VSVDB Version: V%d\n", dv->ver);
		printf("2160p%shz: 1\n", dv->sup_2160p60hz ? "60" : "30");
		printf("Support mode:\n");
		if (dv->Interface != 0x00 && dv->Interface != 0x01) {
			printf("  DV_RGB_444_8BIT\n");
			if (dv->sup_yuv422_12bit)
				printf("  DV_YCbCr_422_12BIT\n");
		}
		printf("  LL_YCbCr_422_12BIT\n");
		if (dv->Interface == 0x01 || dv->Interface == 0x03) {
			if (dv->sup_10b_12b_444 == 0x1)
				printf("  LL_RGB_444_10BIT\n");
			if (dv->sup_10b_12b_444 == 0x2)
				printf("  LL_RGB_444_12BIT\n");
		}
	}
	printf("IEEEOUI: 0x%06x\n", dv->ieeeoui);
	printf("VSVDB: ");
	for (i = 0; i < (dv->length + 1); i++)
		printf("%02x", dv->rawdata[i]);
	printf("\n");
}

static void dv_cap_show(struct hdmitx_dev *hdev)
{
	const struct dv_info *dv = &hdev->RXCap.dv_info;

	printf("dv_cap\n");
	if (dv->ieeeoui != DV_IEEE_OUI) {
		printf("The Rx don't support DolbyVision\n");
		return;
	}
	_dv_cap_show(dv);
}

static void edid_cap_show(struct hdmitx_dev *hdev)
{
	int i;
	struct rx_cap *prxcap = &hdev->RXCap;

	printf("Rx EDID Parse:\n");
	printf("Rx Manufacturer Name: %s\n", prxcap->IDManufacturerName);
	printf("Rx Product Code: %02x%02x\n",
		prxcap->IDProductCode[0], prxcap->IDProductCode[1]);
	printf("Rx Serial Number: %02x%02x%02x%02x\n",
		prxcap->IDSerialNumber[0],
		prxcap->IDSerialNumber[1],
		prxcap->IDSerialNumber[2],
		prxcap->IDSerialNumber[3]);
	printf("Rx Product Name: %s\n", prxcap->ReceiverProductName);

	printf("Manufacture Week: %d\n", prxcap->manufacture_week);
	printf("Manufacture Year: %d\n", prxcap->manufacture_year + 1990);

	printf("Physical size(mm): %d x %d\n",
		prxcap->physical_width, prxcap->physical_height);

	printf("EDID Version: %d.%d\n",
		prxcap->edid_version, prxcap->edid_revision);

/*
 *	printf(
 *		"EDID block number: 0x%x\n", tx_comm->EDID_buf[0x7e]);
 */

	printf("Source Physical Address[a.b.c.d]: %x.%x.%x.%x\n",
			prxcap->vsdb_phy_addr.a, prxcap->vsdb_phy_addr.b,
			prxcap->vsdb_phy_addr.c, prxcap->vsdb_phy_addr.d);

	/* TODO native_vic2 */
	printf("native Mode %x, VIC (native %d):\n",
		prxcap->native_Mode, prxcap->native_vic);

	printf("ColorDeepSupport %x\n", prxcap->ColorDeepSupport);

	for (i = 0; i < prxcap->VIC_count ; i++) {
		printf("%d ", prxcap->VIC[i]);
	}
	printf("\n");
	printf("Audio {format, channel, freq, cce}\n");
	for (i = 0; i < prxcap->AUD_count; i++) {
		printf("{%d, %d, %x, %x}\n",
			prxcap->RxAudioCap[i].audio_format_code,
			prxcap->RxAudioCap[i].channel_num_max,
			prxcap->RxAudioCap[i].freq_cc,
			prxcap->RxAudioCap[i].cc3);
	}
	printf("Speaker Allocation: %x\n", prxcap->RxSpeakerAllocation);
	printf("Vendor: 0x%x ( %s device)\n", prxcap->ieeeoui, (prxcap->ieeeoui) ? "HDMI" : "DVI");

	printf("MaxTMDSClock1 %d MHz\n", prxcap->Max_TMDS_Clock1 * 5);

	if (prxcap->hf_ieeeoui) {
		printf("Vendor2: 0x%x\n",
			prxcap->hf_ieeeoui);
		printf("MaxTMDSClock2 %d MHz\n",
			prxcap->Max_TMDS_Clock2 * 5);
	}

	printf("MaxFRLRate: %d\n", prxcap->max_frl_rate);

	if (prxcap->allm)
		printf("ALLM: %x\n", prxcap->allm);

	if (prxcap->cnc3)
		printf("Game/CNC3: %x\n", prxcap->cnc3);

	printf("vLatency: ");
	if (prxcap->vLatency == LATENCY_INVALID_UNKNOWN)
		printf(" Invalid/Unknown\n");
	else if (prxcap->vLatency == LATENCY_NOT_SUPPORT)
		printf(" UnSupported\n");
	else
		printf(" %d\n", prxcap->vLatency);

	printf("aLatency: ");
	if (prxcap->aLatency == LATENCY_INVALID_UNKNOWN)
		printf(" Invalid/Unknown\n");
	else if (prxcap->aLatency == LATENCY_NOT_SUPPORT)
		printf(" UnSupported\n");
	else
		printf(" %d\n", prxcap->aLatency);

	printf("i_vLatency: ");
	if (prxcap->i_vLatency == LATENCY_INVALID_UNKNOWN)
		printf(" Invalid/Unknown\n");
	else if (prxcap->i_vLatency == LATENCY_NOT_SUPPORT)
		printf(" UnSupported\n");
	else
		printf(" %d\n", prxcap->i_vLatency);

	printf("i_aLatency: ");
	if (prxcap->i_aLatency == LATENCY_INVALID_UNKNOWN)
		printf(" Invalid/Unknown\n");
	else if (prxcap->i_aLatency == LATENCY_NOT_SUPPORT)
		printf(" UnSupported\n");
	else
		printf(" %d\n", prxcap->i_aLatency);

	if (prxcap->video_capability_data)
		printf("Video_Capability_Data: 0x%x\n", prxcap->video_capability_data);
	if (prxcap->colorimetry_data)
		printf("ColorMetry: 0x%x\n", prxcap->colorimetry_data);

	printf("SCDC: %x\n", prxcap->scdc_present);

	printf("RR_Cap: %x\n",
		prxcap->scdc_rr_capable);
	printf("LTE_340M_Scramble: %x\n",
		prxcap->lte_340mcsc_scramble);
	/* dsc capability */
	printf("dsc_10bpc: %d\n",
		 prxcap->dsc_10bpc);
	printf("dsc_12bpc: %d\n",
		 prxcap->dsc_12bpc);
	printf("dsc_16bpc: %d\n",
		 prxcap->dsc_16bpc);
	printf("dsc_all_bpp: %d\n",
		 prxcap->dsc_all_bpp);
	printf("dsc_native_420: %d\n",
		 prxcap->dsc_native_420);
	printf("dsc_1p2: %d\n",
		 prxcap->dsc_1p2);
	printf("dsc_max_slices: 0x%x(%d slices)\n",
		 prxcap->dsc_max_slices, dsc_max_slices_num[prxcap->dsc_max_slices]);
	printf("dsc_max_frl_rate: 0x%x\n",
		 prxcap->dsc_max_frl_rate);
	printf("dsc_total_chunk_bytes: 0x%x\n",
		 prxcap->dsc_total_chunk_bytes);
	if (prxcap->dv_info.ieeeoui == DOVI_IEEEOUI)
		printf("  DolbyVision%d", prxcap->dv_info.ver);

	if (prxcap->hdr_info2.hdr_support)
		printf("  HDR/%d",
			prxcap->hdr_info2.hdr_support);
	if (prxcap->hdr_info.sbtm_info.sbtm_support)
		printf("  SBTM");
	if (prxcap->dc_y444 || prxcap->dc_30bit || prxcap->dc_30bit_420)
		printf("  DeepColor");
	printf("\n");
	printf("additional_vsif_num: %d\n", prxcap->additional_vsif_num);
	printf("ifdb_present: %d\n", prxcap->ifdb_present);
	/*
	 * for checkvalue which maybe used by application to adjust
	 * whether edid is changed
	 */
	printf("checkvalue: %s\n", prxcap->hdmichecksum);

}

static void update_native_mode_policy(struct hdmitx_dev *hdev)
{
	const struct hdmi_timing *timing;
	const char *mode_name = NULL;
	enum hdmi_vic native_vic;

	if (!hdev) {
		env_set("is.bestmode", NULL);
		return;
	}

	native_vic = hdev->RXCap.native_vic;
	if (!native_vic)
		native_vic = hdev->RXCap.preferred_mode;

	timing = hdmitx_mode_vic_to_hdmi_timing(native_vic);
	if (!timing || !timing->name)
		goto clear_bestmode;

	mode_name = timing->sname ? timing->sname : timing->name;

	/*
	 * Some sinks advertise 4K modes in EDID, but their native timing is
	 * still 1080p or below. When they also lack HDR/DV capability, keep
	 * the boot policy on the native timing instead of auto-promoting to
	 * the highest supported mode.
	 */
	if (timing->h_active <= 1920 && timing->v_active <= 1080 &&
	    !is_tv_support_hdr(hdev) &&
	    !is_tv_support_dv(hdev)) {
		env_set("hdmimode", mode_name);
		env_set("is.bestmode", "false");
		printf("sink native mode %s, disable best policy\n",
		       mode_name ? mode_name : "unknown");
		return;
	}

clear_bestmode:
	env_set("is.bestmode", NULL);
}

static int do_info(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	struct hdmi_format_para *para;

	if (!hdev) {
		pr_info("null hdmitx dev\n");
		return CMD_RET_FAILURE;
	}
	if (!hdev->para) {
		printf("null hdmitx para\n");
		return CMD_RET_FAILURE;
	}

	para = hdev->para;
	printf("current mode %s vic %d\n", para->timing.name, hdev->vic);
	printf("cd%d cs%d cr%d\n", para->cd, para->cs, para->cr);
	printf("enc_idx %d\n", hdev->enc_idx);
	printf("frac_rate: %d\n", hdev->frac_rate_policy);
	printf("Rx EDID info\n");
	dump_full_edid(hdev->rawedid);
	disp_cap_show(hdev);
	vesa_cap_show(hdev);
	aud_cap_show(hdev);
	hdr_cap_show(hdev);
	dv_cap_show(hdev);
	dc_cap_show(hdev);
	edid_cap_show(hdev);
	printf("dsc policy: %d, enable: %d\n", hdev->tx_common.tx_hw->hdmi_tx_cap.dsc_policy,
	       para->dsc_en);
	printf("frl_rate: %d\n", hdev->para->frl_rate);
	return 1;
}

static int xtochar(int num, char *checksum)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	if (((hdev->rawedid[num] >> 4) & 0xf) <= 9)
		checksum[0] = ((hdev->rawedid[num] >> 4) & 0xf) + '0';
	else
		checksum[0] = ((hdev->rawedid[num] >> 4) & 0xf) - 10 + 'a';

	if ((hdev->rawedid[num] & 0xf) <= 9)
		checksum[1] = (hdev->rawedid[num] & 0xf) + '0';
	else
		checksum[1] = (hdev->rawedid[num] & 0xf) - 10 + 'a';

	return 0;
}

/*
 * hdr_priority definition:
 *   strategy1: bit[3:0]
 *       0: original cap
 *       1: disable dolby vision cap
 *       2: disable dolby vision and hdr/hlg cap
 *   strategy2:
 *       bit4: 1: disable dv  0:enable dv
 *       bit5: 1: disable hdr10/hdr10+  0: enable hdr10/hdr10+
 *       bit6: 1: disable hlg  0: enable hlg
 *   bit28-bit31 choose strategy: bit[31:28]
 *       0: strategy1
 *       1: strategy2
 */

/*
 * for uboot, there is no need to dynamically change the hdr_priority as
 * kernel. So below functions only implement the disable_xxx_info() function,
 * and leave the enable_xxx_info as blank
 */

/* dv_info */
static void enable_dv_info(struct dv_info *des, const struct dv_info *src)
{
	if (!des || !src)
		return;
}

static void disable_dv_info(struct dv_info *des)
{
	if (!des)
		return;

	memset(des, 0, sizeof(*des));
}

/* hdr10 */
static void enable_hdr10_info(struct hdr_info *des, const struct hdr_info *src)
{
	if (!des || !src)
		return;
}

static void disable_hdr10_info(struct hdr_info *des)
{
	if (!des)
		return;

	des->hdr_support = des->hdr_support & 0xB;
	des->static_metadata_type1 = 0;
	des->lumi_max = 0;
	des->lumi_avg = 0;
	des->lumi_min = 0;
}

/* hdr10plus */
static void enable_hdr10p_info(struct hdr10_plus_info *des, const struct hdr10_plus_info *src)
{
	if (!des || !src)
		return;
}

static void disable_hdr10p_info(struct hdr10_plus_info *des)
{
	if (!des)
		return;

	memset(des, 0, sizeof(*des));
}

/* hlg */
static void enable_hlg_info(struct hdr_info *des, const struct hdr_info *src)
{
	if (!des || !src)
		return;
}

static void disable_hlg_info(struct hdr_info *des)
{
	if (!des)
		return;

	des->hdr_support = des->hdr_support & 0x7;
}

static void enable_all_hdr_info(struct rx_cap *prxcap)
{
	if (!prxcap)
		return;
}

static void update_hdr_strategy1(struct rx_cap *prxcap, u32 strategy)
{
	if (!prxcap)
		return;

	switch (strategy) {
	case 0:
		enable_all_hdr_info(prxcap);
		break;
	case 1:
		disable_dv_info(&prxcap->dv_info);
		break;
	case 2:
		disable_dv_info(&prxcap->dv_info);
		disable_hdr10_info(&prxcap->hdr_info);
		disable_hdr10p_info(&prxcap->hdr_info.hdr10plus_info);
		disable_hlg_info(&prxcap->hdr_info);
		break;
	default:
		break;
	}
}

static void update_hdr_strategy2(struct rx_cap *prxcap, u32 strategy)
{
	if (!prxcap)
		return;

	/* bit4: 1 disable dv  0 enable dv */
	if (strategy & BIT(4))
		disable_dv_info(&prxcap->dv_info);
	else
		enable_dv_info(&prxcap->dv_info, NULL);
	/* bit5: 1 disable hdr10/hdr10+   0 enable hdr10/hdr10+ */
	if (strategy & BIT(5)) {
		disable_hdr10_info(&prxcap->hdr_info);
		disable_hdr10p_info(&prxcap->hdr_info.hdr10plus_info);
	} else {
		enable_hdr10_info(&prxcap->hdr_info, NULL);
		enable_hdr10p_info(&prxcap->hdr_info.hdr10plus_info, NULL);
	}
	/* bit6: 1 disable hlg   0 enable hlg */
	if (strategy & BIT(6))
		disable_hlg_info(&prxcap->hdr_info);
	else
		enable_hlg_info(&prxcap->hdr_info, NULL);
}

static int hdmitx_set_hdr_priority(struct rx_cap *prxcap, u32 hdr_priority)
{
	u32 choose = 0;
	u32 strategy = 0;

	if (!prxcap)
		return -1;

	printf("%s, set hdr_prio: %u\n", __func__, hdr_priority);
	/* choose strategy: bit[31:28] */
	choose = (hdr_priority >> 28) & 0xf;
	switch (choose) {
	case 0:
		strategy = hdr_priority & 0xf;
		update_hdr_strategy1(prxcap, strategy);
		break;
	case 1:
		strategy = hdr_priority & 0xf0;
		update_hdr_strategy2(prxcap, strategy);
		break;
	default:
		break;
	}
	return 0;
}

void hdmitx_update_dv_strategy_info(struct dv_info *dv)
{
	if (dv->ver == 0) {
		if (dv->length == 0x19)
			dv->support_DV_RGB_444_8BIT = 1;
	}

	if (dv->ver == 1) {
		if (dv->length == 0x0B) {
			dv->support_DV_RGB_444_8BIT = 1;
			if (dv->low_latency == 0x01)
				dv->support_LL_YCbCr_422_12BIT = 1;
		} else if (dv->length == 0x0E) {
			dv->support_DV_RGB_444_8BIT = 1;
		}
	}

	if (dv->ver == 2) {
		if (dv->length >= 0x0B) {
			if (dv->Interface != 0x00 && dv->Interface != 0x01)
				dv->support_DV_RGB_444_8BIT = 1;
			dv->support_LL_YCbCr_422_12BIT = 1;
			if (dv->Interface == 0x01 || dv->Interface == 0x03) {
				if (dv->sup_10b_12b_444 == 0x1)
					dv->support_LL_RGB_444_10BIT = 1;
				if (dv->sup_10b_12b_444 == 0x2)
					dv->support_LL_RGB_444_12BIT = 1;
			}
		}
	}
}

static void get_parse_edid_data(struct hdmitx_dev *hdev)
{
	int hdr_priority = get_hdr_strategy_priority();

	hdmitx_config_i2c_rate(DDC_I2C_50K);
	hdev->hwop.read_edid(hdev->rawedid);
	if (hdmitx_edid_is_all_zeros(hdev->rawedid)) {
		pr_info("First read edid all 0 data\n");
		hdev->hwop.read_edid(hdev->rawedid);
	}

	/* If EDID is not correct at first time, then retry */
	if (hdmitx_edid_check_data_valid(hdev->RXCap.edid_check, hdev->rawedid) == false) {
		hdmitx_config_i2c_rate(DDC_I2C_25K);
		pr_info("config i2c 25k and read edid again\n");
		msleep(20);

		/* start reading edid second time */
		hdev->hwop.read_edid(hdev->rawedid);
		if (hdmitx_edid_is_all_zeros(hdev->rawedid))
			hdev->hwop.read_edid(hdev->rawedid);

		hdmitx_config_i2c_rate(DDC_I2C_50K);
		pr_info("Recovery i2c 50k\n");
		msleep(20);
	}

	/* dump edid raw data */
	dump_full_edid(hdev->rawedid);

	/* parse edid data */
	hdmitx_edid_parse(&hdev->RXCap, hdev->rawedid);
	hdmitx_cec_phy_addr_parse(&hdev->RXCap, hdev->rawedid);
	hdmitx_audio_parse(&hdev->RXCap, hdev->rawedid);

	/* Update the member variables used by the dv running strategy */
	hdmitx_update_dv_strategy_info(&hdev->RXCap.dv_info);
	hdmitx_update_dv_strategy_info(&hdev->RXCap.dv_info2);

	/*
	 * For the first boot after burning, if the hdr_priority environment
	 * variable is not configured, need to set it manually to avoid
	 * the inconsistency between the value of the hdr_priority environment
	 * variable and the result of the Google hdr policy during the boot
	 * process, causing the TV to flash black.
	 * AndroidU use strategy2: default DV priority
	 * 268435456 = 0x10000000, DV priority.
	 * If the DV library is not burned, the computer may flash black when
	 * it is turned on for the first time after burning.
	 * Linux Yocto not set.
	 */
	if (hdr_priority == -1) {
#ifndef CONFIG_YOCTO
		hdr_priority = 268435456;
		env_set("hdr_priority", "268435456");
#endif
	}

	memcpy(&hdev->tx_common.rxcap, &hdev->RXCap, sizeof(hdev->tx_common.rxcap));
}

/* policy process: to find the output mode/attr/dv_type */
void scene_process(struct hdmitx_dev *hdev,
	struct meson_policy_out *output)
{
	struct meson_policy_in input;

	hdmitx_set_mode_policy();
	memset(&input, 0, sizeof(struct meson_policy_in));
	get_hdmi_input(hdev, &input);
	hdmitx_get_policy_output(output);
}

static int _do_get_parse_edid(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	unsigned char *edid = hdev->rawedid;
	unsigned char *store_checkvalue;
	unsigned int i;
	unsigned int checkvalue[4];
	unsigned int checkvalue1;
	unsigned int checkvalue2;
	char checksum[11];
	unsigned char def_cksum[] = {'0', 'x', '0', '0', '0', '0', '0', '0', '0', '0', '\0'};
	char *hdmimode;
	char *colorattribute;
	int user_dv_mode;
	char *last_output_mode;
	char *last_colorattribute;
	int last_dv_status;
	bool over_write = false;
	char dv_type[2] = {0};
	struct meson_policy_out output;
	struct hdmi_format_para *para = NULL;
	bool mode_support = false;
	int hdr_priority = get_hdr_strategy_priority();
	/*
	 * hdmi_mode / colorattribute may be null or "none".
	 * if either is null or "none", it means user not
	 * selected manually, and need to select the best
	 * mode or colorattribute by policy
	 */
	bool no_manual_output = false;
	/*
	 * The hdmitx driver gets the value of env too early in hdmitx21_init.
	 * The value of emmc's env partition has not been loaded yet.
	 * Therefore, the value obtained at this time is the data saved at compile time,
	 * which is the default value defined in board.h.
	 * To prevent this case, need to get the value of env later
	 */
	char *dongle_mode = env_get("dongle_mode");
	char *dsc_policy = env_get("dsc_policy");
	char *edid_check = env_get("edid_check");
	char tmp_sel_hdmimode[MESON_MODE_LEN] = {0};
	struct tx_cap *txcap = &hdev->tx_common.tx_hw->hdmi_tx_cap;

	if (dongle_mode && (dongle_mode[0] == '1'))
		hdev->dongle_mode = 1;
	if (!dsc_policy) {
		txcap->dsc_policy = 0;
	} else {
		if (strcmp(dsc_policy, "0") == 0)
			txcap->dsc_policy = 0;
		else if (strcmp(dsc_policy, "1") == 0)
			txcap->dsc_policy = 1;
		else if (strcmp(dsc_policy, "2") == 0)
			txcap->dsc_policy = 2;
		else if (strcmp(dsc_policy, "3") == 0)
			txcap->dsc_policy = 3;
		else if (strcmp(dsc_policy, "4") == 0)
			txcap->dsc_policy = 4;
		else
			txcap->dsc_policy = 0;
	}
	if (edid_check && edid_check[0] != '\0') {
		u8 tmp = edid_check[0] - '0';

		if (tmp <= 3)
			hdev->RXCap.edid_check = tmp;
		else
			hdev->RXCap.edid_check = 0;
	} else {
		hdev->RXCap.edid_check = 0;
	}
	printf("[%s][%d] dongle_mode=[%d], dsc_policy=[%d], edid_check=[%d]\n", __func__, __LINE__,
	       hdev->dongle_mode, txcap->dsc_policy, hdev->RXCap.edid_check);

	memset(edid, 0, EDID_BLK_SIZE * EDID_MAX_BLOCK);

	if (!hdev->hpd_state) {
		printf("HDMI HPD low, no need parse EDID\n");
		return 1;
	}
	memset(&output, 0, sizeof(struct meson_policy_out));

	get_parse_edid_data(hdev);
	update_native_mode_policy(hdev);
	hdmitx_qms_map_vic(hdev);
	/*
	 * QMS BRR selection
	 * 120 or 60
	 * TX cap & Rx Cap
	 */
	if (0)
		qms_scene_pre_process(hdev);

	/* check if the tv has changed or anything wrong */
	store_checkvalue = (unsigned char *)env_get("hdmichecksum");
	/* get user selected output mode/color */
	colorattribute = env_get("user_colorattribute");
	hdmimode = env_get("hdmimode");
	user_dv_mode = get_ubootenv_dv_type();

	last_output_mode = env_get("outputmode");
	last_colorattribute = env_get("colorattribute");
	last_dv_status = get_ubootenv_dv_status();
	if (!store_checkvalue)
		store_checkvalue = def_cksum;

	printf("read hdmichecksum: %s, user hdmimode: %s, colorattribute: %s, dv_type: %d\n",
	       store_checkvalue, hdmimode ? hdmimode : "null",
	       colorattribute ? colorattribute : "null", user_dv_mode);

	for (i = 0; i < 4; i++) {
		if (('0' <= store_checkvalue[i * 2 + 2]) && (store_checkvalue[i * 2 + 2] <= '9'))
			checkvalue1 = store_checkvalue[i * 2 + 2] - '0';
		else
			checkvalue1 = store_checkvalue[i * 2 + 2] - 'W';
		if (('0' <= store_checkvalue[i * 2 + 3]) && (store_checkvalue[i * 2 + 3] <= '9'))
			checkvalue2 = store_checkvalue[i * 2 + 3] - '0';
		else
			checkvalue2 = store_checkvalue[i * 2 + 3] - 'W';
		checkvalue[i] = checkvalue1 * 16 + checkvalue2;
	}

	if (checkvalue[0] != hdev->rawedid[0x7f]  ||
	    checkvalue[1] != hdev->rawedid[0xff]  ||
	    checkvalue[2] != hdev->rawedid[0x17f] ||
	    checkvalue[3] != hdev->rawedid[0x1ff]) {
		hdev->RXCap.edid_changed = 1;

		checksum[0] = '0';
		checksum[1] = 'x';
		for (i = 0; i < 4; i++)
			xtochar(0x80 * i + 0x7f, &checksum[2 * i + 2]);
		checksum[10] = '\0';
		memcpy(hdev->RXCap.hdmichecksum, checksum, 10);
		printf("TV has changed, now crc: %s\n", checksum);
	} else {
		memcpy(hdev->RXCap.hdmichecksum, store_checkvalue, 10);
		printf("TV is same, checksum: %s\n", hdev->RXCap.hdmichecksum);
	}

	/* check user have selected both mode/color or not */
	if (!hdmimode || !strcmp(hdmimode, "none") ||
		!colorattribute || !strcmp(colorattribute, "none"))
		no_manual_output = true;
	else
		no_manual_output = false;

	if (!no_manual_output) {
		/* check current user selected mode + color support or not */
		if (is_mode_name_frac(hdmimode))
			convert_name_frac2int(hdmimode, tmp_sel_hdmimode);
		else
			snprintf(tmp_sel_hdmimode, sizeof(tmp_sel_hdmimode), "%s", hdmimode);

		para = hdmitx21_get_fmtpara(tmp_sel_hdmimode, colorattribute);
		if (!hdmitx_common_validate_format_para(&hdev->tx_common, para)) {
			mode_support = true;
		} else {
			printf("saved output mode not supported!\n");
			mode_support = false;
		}

		/*
		 * if user selected mode/color/dv type which saved in ubootenv of
		 * hdmimode/user_colorattribute/user_prefer_dv_type are different
		 * with last actual output mode/color/dv type which saved in
		 * ubootenv of outputmode/colorattribute/dolby_status, then it means
		 * that the user selected format is over-written by policy(for example:
		 * firstly user has selected HDR priority to HDR, and select color
		 * to rgb,12bit(now the "user_colorattribute" env will be "rgb,12bit"),
		 * but then it selected HDR priority to DV, the actual output color
		 * will be "444,8bit" or "422,12bit" according to dv type, and
		 * the ubootenv "colorattribute" will be "444,8bit" or "422,12bit"),
		 * then uboot should use the policy to select the output format,
		 * otherwise, uboot use hdmimode/user_colorattribute/user_prefer_dv_type
		 * env, while system use outputmode/colorattribute/dolby_status env,
		 * there will be always a mode change during bootup
		 */
		if (mode_support) {
			/*
			 * note that for T7 multi-display, it may store panel in
			 * "outputmode" env, and will always run uboot policy
			 */
			if (!last_output_mode || strcmp(hdmimode, last_output_mode))
				over_write = true;
			else if (!last_colorattribute ||
				strcmp(colorattribute, last_colorattribute))
				over_write = true;
			else if (user_dv_mode != last_dv_status)
				over_write = true;
			else
				over_write = false;

			if (over_write)
				printf("last output_mode:%s, colorattribute:%s, dolby_status:%d\n",
				last_output_mode ? last_output_mode : "null",
				last_colorattribute ? last_colorattribute : "null",
				last_dv_status);
		}
	}
	/*
	 * When outputting frl mode, if frl training fails under uboot,
	 * in order to ensure that it is displayed under uboot, change
	 * to the default TMDS mode for output display. systemctrl
	 * maintains the original 8k policy. After the subsequent systermctrl
	 * starts running, if it is checked that the current output is not the
	 * original frl mode, it will switch to the original frl mode.
	 */
	if (hdev->frl_train_fail_flag) {
		save_default_720p();
	} else if (hdev->RXCap.edid_changed || no_manual_output || !mode_support || over_write) {
	/*
	 * 4 cases need to decide output by uboot mode select policy:
	 * 1.TV changed
	 * 2.either hdmimode or colorattribute is NULL or "none",
	 * which means that user have not selected mode or colorattribute,
	 * and need to select the auto best mode or best colorattribute.
	 * 3.user selected mode not supported by uboot (probably
	 * means mode select policy or edid parse between sysctrl and
	 * uboot have some gap), then need to find proper output mode
	 * with uboot policy.
	 * 4.user selected mode is over written by system policy
	 */
		/* find proper mode if EDID changed */
		scene_process(hdev, &output);
		env_set("hdmichecksum", hdev->RXCap.hdmichecksum);
		if (hdmitx_edid_check_data_valid(hdev->RXCap.edid_check, hdev->rawedid)) {
			/*
			 * SWPL-34712: if EDID parsing error case, not save env,
			 * only output default mode(480p,RGB,8bit). after
			 * EDID read OK, systemcontrol will recover the hdmi
			 * mode from env, to avoid keep the default hdmi output
			 */
			memcpy(sel_hdmimode, output.displaymode,
				sizeof(output.displaymode));
			/* The outputmode must be saved based on the value of connectorX_type. */
			if (env_get("connector0_type") &&
			    is_valid_hdmi(env_get("connector0_type"))) {
				env_set("outputmode", output.displaymode);
			} else if (env_get("connector1_type") &&
			is_valid_hdmi(env_get("connector1_type"))) {
				env_set("outputmode2", output.displaymode);
			} else if (env_get("connector2_type") &&
			is_valid_hdmi(env_get("connector2_type"))) {
				env_set("outputmode3", output.displaymode);
			} else {
				pr_info("no config connectorX_type, save default %s outputmode\n",
					output.displaymode);
				env_set("outputmode", output.displaymode);
			}
			env_set("colorattribute",
			       output.deepcolor);
			/*
			 * if change from DV TV to HDR/SDR TV, don't change
			 * DV status to disabled, as DV core need to be enabled.
			 * that's to say connect DV TV & output DV-> power down box ->
			 * connect HDR/SDR TV -> power on box, the dolby_status
			 * will keep the same as that when connect DV TV under follow sink.
			 */
			if (output.amdv_type != get_ubootenv_dv_status() &&
			    output.amdv_type != DOLBY_VISION_DISABLE) {
				sprintf(dv_type, "%d", output.amdv_type);
				env_set("dolby_status", dv_type);
				/*
				 * according to the policy of systemcontrol,
				 * if current DV mode is not supported by TV
				 * EDID, DV type maybe changed to one witch
				 * TV support, and need VPP/DV module to
				 * update new DV output mode.
				 */
				printf("update dolby_status: %d\n",
				       output.amdv_type);
			}
		} else {
			save_default_720p();
		}
		printf("update outputmode: %s\n", sel_hdmimode);
		printf("update colorattribute: %s\n", env_get("colorattribute"));
		printf("update hdmichecksum: %s\n", env_get("hdmichecksum"));
	} else {
		memset(sel_hdmimode, 0, sizeof(sel_hdmimode));
		memcpy(sel_hdmimode, hdmimode, strlen(hdmimode));
		/* The outputmode must be saved based on the value of connectorX_type */
		if (env_get("connector0_type") &&
		    is_valid_hdmi(env_get("connector0_type"))) {
			env_set("outputmode", hdmimode);
		} else if (env_get("connector1_type") &&
			is_valid_hdmi(env_get("connector1_type"))) {
			env_set("outputmode2", hdmimode);
		} else if (env_get("connector2_type") &&
			is_valid_hdmi(env_get("connector2_type"))) {
			env_set("outputmode3", hdmimode);
		} else {
			pr_info("no config connectorX_type, save default %s outputmode\n",
				hdmimode);
			env_set("outputmode", hdmimode);
		}
		env_set("colorattribute", colorattribute);
	}
	env_set("save_outputmode", sel_hdmimode);
	/*
	 * ubootenv dolby_status is used for is_dv_preference() decision,
	 * system_control save current dv output status in it.
	 * it will be used by dv module later to decide DV output later.
	 * if currently adaptive hdr, then we should set dolby_status to
	 * 0, so that DV module won't enable DV.
	 */
	if (get_hdr_policy() == 1)
		env_set("dolby_status", 0);

	hdmi_mode_frac_preprocess();
	memset(tmp_sel_hdmimode, 0, ARRAY_SIZE(tmp_sel_hdmimode));
	if (is_mode_name_frac(sel_hdmimode))
		convert_name_frac2int(sel_hdmimode, tmp_sel_hdmimode);
	else
		memcpy(tmp_sel_hdmimode, sel_hdmimode, sizeof(tmp_sel_hdmimode));
	hdev->para = hdmitx21_get_fmtpara(tmp_sel_hdmimode, env_get("colorattribute"));
	hdev->vic = hdev->para->timing.vic;
	/*
	 * update the hdr/hdr10+/dv capabilities in the end of scene_process.
	 * In order to be consistent with the HWC mode output policy, the real
	 * capabilities of the TV need to be used when executing the uboot mode
	 * policy. Finally, the corresponding hdr_cap/dv_cap needs to be blocked
	 * based on hdr_priority.
	 * eg: TV and BOX all support 1080p60hz DV, not support 1080p120hz DV, support HDR10, SDR
	 * scene: UI choose 1080p120hz, always DV, reboot.
	 * if update the hdr/hdr10+/dv capabilities before scene_process, uboot
	 * scene_process executes sdr policy, but hwc executes hdr policy, Inconsistent
	 * output modes lead to black flash
	 */
	if (hdr_priority != -1) {
		hdmitx_set_hdr_priority(&hdev->RXCap, hdr_priority);
		memcpy(&hdev->tx_common.rxcap, &hdev->RXCap, sizeof(hdev->tx_common.rxcap));
	}
	hdmitx_mask_rx_info(hdev);
	hdev->para->frl_rate = hdmitx_select_frl_rate(&hdev->para->dsc_en,
						      hdev->tx_common.tx_hw->hdmi_tx_cap.dsc_policy,
						      hdev->para->vic, hdev->para->cs,
						      hdev->para->cd);
	return 0;
}

static int do_get_parse_edid(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	return _do_get_parse_edid(cmdtp, flag, argc, argv);
}

static int do_dsc_policy(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	struct tx_cap *txcap = &hdev->tx_common.tx_hw->hdmi_tx_cap;

	if (argc < 1)
		return cmd_usage(cmdtp);

	if (strcmp(argv[1], "0") == 0)
		txcap->dsc_policy = 0;
	else if (strcmp(argv[1], "1") == 0)
		txcap->dsc_policy = 1;
	else if (strcmp(argv[1], "2") == 0)
		txcap->dsc_policy = 2;
	else if (strcmp(argv[1], "3") == 0)
		txcap->dsc_policy = 3;
	else if (strcmp(argv[1], "4") == 0)
		txcap->dsc_policy = 4;
	else
		printf("note: please set dsc policy as 0~4\n");
	if (txcap->dsc_policy <= 4)
		printf("use dsc policy: %d\n", txcap->dsc_policy);

	return CMD_RET_SUCCESS;
}

static int do_manual_frl_rate(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	unsigned int temp = 0;
	char *ptr;

	/* if rx don't support FRL, return */
	if (!hdev->RXCap.max_frl_rate) {
		printf("rx not support FRL\n");
		return 0;
	}

	temp = strtoul(argv[1], &ptr, 16);
	/* forced FRL rate setting */
	if (temp <= 6) {
		hdev->manual_frl_rate = temp;
		pr_info("force set frl_rate as %d\n", hdev->manual_frl_rate);
	} else {
		pr_info("error: should set frl_rate in 0 ~ 6\n");
	}
	if (hdev->manual_frl_rate > hdev->RXCap.max_frl_rate)
		pr_info("warning: larger than rx max_frl_rate %d\n", hdev->RXCap.max_frl_rate);
	return 0;
}

static int do_manual_dfm_type(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();
	unsigned int temp = 0;
	char *ptr;

	temp = strtoul(argv[1], &ptr, 10);
	/* forced dfm_type setting */
	if (temp <= 2) {
		hdev->dfm_type = temp;
		pr_info("force set dfm_type as %d\n", hdev->dfm_type);
	} else {
		pr_info("error: should set frl_rate in 0 ~ 2\n");
	}
	return 0;
}

#ifdef CONFIG_EFUSE_OBJ_API
static int do_efuse_show(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	get_hdmi_efuse(hdev);
	pr_info("FEAT_DISABLE_HDMI_60HZ = %d\n", hdev->tx_common.efuse_dis_hdmi_4k60);
	pr_info("FEAT_DISABLE_OUTPUT_4K = %d\n", hdev->tx_common.efuse_dis_output_4k);
	pr_info("FEAT_DISABLE_HDCP_TX_22 = %d\n", hdev->tx_common.efuse_dis_hdcp_tx22);
	pr_info("FEAT_DISABLE_HDMI_TX_3D = %d\n", hdev->tx_common.efuse_dis_hdmi_tx3d);
	pr_info("FEAT_DISABLE_HDMI = %d\n", hdev->tx_common.efuse_dis_hdcp_tx14);

	return 0;
}
#endif

static void vout_hdmi_hpd(struct hdmitx_dev *hdev, int hpd_st)
{
	char *hdmimode;
	char *colorattribute;

	/* get hdmi mode and colorattribute from env */
	hdmimode = env_get("hdmimode");
	if (hdmimode)
		printf("%s: hdmimode=%s\n", __func__, hdmimode);

	colorattribute = env_get("colorattribute");
	if (colorattribute)
		printf("%s: colorattribute=%s\n", __func__, colorattribute);

	/*
	 * Check whether the current connector is HDMI or CVBS,
	 * and set a new value for the outputmode based on the HPD status.
	 * In this way, the LCD will not be processed.
	 * if hpd_st high, outputmode and connector0_type will be saved on hdmi side
	 * if hpd_st low, outputmode and connector0_type will be saved on cvbs side
	 */
	if (!hpd_st) {
		env_set("hdmimode", "none");
		env_set("outputmode", "none");
		env_set("hdmichecksum", "0x00000000");
		env_set("connector0_type", "HDMI-A-A");
	} else {
		if (env_get("outputmode")) {
			if (!strstr(env_get("outputmode"), "hz"))
				env_set("outputmode", "1080p60hz");
		} else {
			printf("ERROR %s: outputmode env is NULL\n", __func__);
			env_set("outputmode", "1080p60hz");
		}
		switch (hdev->enc_idx) {
		case 0:
			env_set("connector0_type", "HDMI-A-A");
			break;
		case 1:
			env_set("connector0_type", "HDMI-A-B");
			break;
		case 2:
			env_set("connector0_type", "HDMI-A-C");
			break;
		}
	}
}

static void vout2_hdmi_hpd(struct hdmitx_dev *hdev, int hpd_st)
{
	char *hdmimode;
	char *colorattribute;

	/* get hdmi mode and colorattribute from env */
	hdmimode = env_get("hdmimode");
	if (hdmimode)
		printf("%s: hdmimode=%s\n", __func__, hdmimode);
	colorattribute = env_get("colorattribute");
	if (colorattribute)
		printf("%s: colorattribute=%s\n", __func__, colorattribute);

	/*
	 * Check whether the current connector is HDMI or CVBS,
	 * and set a new value for the outputmode2 based on the HPD status.
	 * if hpd_st high, outputmode2 will be saved on hdmi side
	 * if hpd_st low, outputmode2 will be saved on cvbs side
	 */
	if (!hpd_st) {
		env_set("hdmimode", "none");
		env_set("outputmode2", "none");
		env_set("hdmichecksum", "0x00000000");
	} else {
		if (env_get("outputmode2")) {
			if (!strstr(env_get("outputmode2"), "hz"))
				env_set("outputmode2", "1080p60hz");
		} else {
			printf("ERROR %s: outputmode2 env is NULL\n", __func__);
			env_set("outputmode2", "1080p60hz");
		}
	}
}

int do_hpd_detect(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	char *st;
	int hpd_st = 0;
	unsigned long i = 0;
	/* some TV sets pull hpd high 1.3S after detect pwr5v high */
	unsigned long hdmitx_hpd_wait_cnt = 15;
#ifdef CONFIG_AML_HDMITX20
	struct hdmitx_dev *hdev = hdmitx_get_hdev();
#else
	struct hdmitx_dev *hdev = get_hdmitx21_device();
#endif
	unsigned short on_connector_dev = vout_connector_check(0);

	char *outputmode, *outputmode2, *connector0_type, *connector1_type;

	if (env_get_yesno("hdmitx_hpd_bypass") == 1) {
		printf("hdmitx_hpd_bypass detect\n");
		return 0;
	}

	st = env_get("hdmitx_hpd_wait_cnt");
	if (st)
		hdmitx_hpd_wait_cnt = simple_strtoul(st, NULL, 10);
	hpd_st = hdev->hwop.get_hpd_state();

	if (!hpd_st) {
		/* For some TV, they cost extra time to pullup HPD after 5V */

		for (i = 0; i < hdmitx_hpd_wait_cnt; i++) {
			mdelay(100);
			hpd_st = hdev->hwop.get_hpd_state();
			if (hpd_st) {
				printf("hpd delay %lu ms\n", (i + 1) * 100);
				break;
			}
		}
	}
	printf("%s, hpd_state=%d\n", __func__, hpd_st);

#ifdef	CONFIG_MAX_BOOT_TIME
	if (!hpd_st)
		env_set_ulong("hpd_detect", i * 100 * 1000);
#endif

	get_kernel_enc_idx_clk_source(hdev);

	outputmode = env_get("outputmode");
	outputmode2 = env_get("outputmode2");
	connector0_type = env_get("connector0_type");
	connector1_type = env_get("connector1_type");

	printf("%s: outputmode=%s, outputmode2=%s, connector0_type=%s, connector1_type=%s\n",
		__func__,
		outputmode ? outputmode : "NULL",
		outputmode2 ? outputmode2 : "NULL",
		connector0_type ? connector0_type : "NULL",
		connector1_type ? connector1_type : "NULL");

	/*
	 * lacks the both env "connector0_type" and "connector1_type"
	 * set "HDMI-A-A" for "connector0_type", and notice to burn the whole image
	 */
	if (!connector0_type && !connector1_type) {
		env_set("connector0_type", "HDMI-A-A");
		printf("ERROR %s, miss env connectorX_type, must burn the whole image\n", __func__);
		printf("%s:set default connector0_type=%s\n", __func__, env_get("connector0_type"));
	}
	/*
	 * Check whether the current connector is HDMI or CVBS
	 * In this way, the LCD will not be processed.
	 */
	for (i = 0; i < 3; i++) {
		on_connector_dev = vout_connector_check(i);
		if ((on_connector_dev & CONNECTOR_DEV_MASK) == CONNECTOR_DEV_HDMI ||
			(on_connector_dev & CONNECTOR_DEV_MASK) == CONNECTOR_DEV_CVBS) {
			if (i == 0) {
				vout_hdmi_hpd(hdev, hpd_st);
			} else if (i == 1) {
				vout2_hdmi_hpd(hdev, hpd_st);
			} else {
				printf("warning unregistered connectorX_type\n");
				vout_hdmi_hpd(hdev, hpd_st);
			}
		}
	}

	hdev->hpd_state = hpd_st;
	return hpd_st;
}

static cmd_tbl_t cmd_hdmi_sub[] = {
	U_BOOT_CMD_MKENT(hpd, 1, 1, do_hpd_detect, "", ""),
	U_BOOT_CMD_MKENT(rx_det, 1, 1, do_rx_det, "", ""),
	U_BOOT_CMD_MKENT(output, 3, 1, do_output, "", ""),
	U_BOOT_CMD_MKENT(clkmsr, 3, 1, do_clkmsr, "", ""),
	U_BOOT_CMD_MKENT(blank, 3, 1, do_blank, "", ""),
	U_BOOT_CMD_MKENT(off, 1, 1, do_off, "", ""),
	U_BOOT_CMD_MKENT(dump, 1, 1, do_dump, "", ""),
	U_BOOT_CMD_MKENT(info, 1, 1, do_info, "", ""),
	U_BOOT_CMD_MKENT(reg, 3, 1, do_reg, "", ""),
	U_BOOT_CMD_MKENT(edid, 1, 1, do_edid, "", ""),
	U_BOOT_CMD_MKENT(get_parse_edid, 1, 1, do_get_parse_edid, "", ""),
	U_BOOT_CMD_MKENT(dsc_policy, 1, 1, do_dsc_policy, "", ""),
	U_BOOT_CMD_MKENT(frl_rate, 1, 1, do_manual_frl_rate, "", ""),
	U_BOOT_CMD_MKENT(dfm_type, 1, 1, do_manual_dfm_type, "", ""),
#ifdef CONFIG_EFUSE_OBJ_API
	U_BOOT_CMD_MKENT(efuse, 1, 1, do_efuse_show, "", ""),
#endif
	U_BOOT_CMD_MKENT(pbist, 3, 1, do_pbist, "", ""),
	U_BOOT_CMD_MKENT(debug, 3, 1, do_debug, "", ""),
	U_BOOT_CMD_MKENT(clk_analog_path, 3, 1, do_clk_path_config, "", ""),
	U_BOOT_CMD_MKENT(get_rterm, 3, 1, get_rterm, "", ""),
};

static int do_hdmitx(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	cmd_tbl_t *c;

	if (argc < 2)
		return cmd_usage(cmdtp);

	argc--;
	argv++;

	c = find_cmd_tbl(argv[0], &cmd_hdmi_sub[0], ARRAY_SIZE(cmd_hdmi_sub));

	if (c)
		return  c->cmd(cmdtp, flag, argc, argv);
	else
		return cmd_usage(cmdtp);
}

U_BOOT_CMD(hdmitx, CONFIG_SYS_MAXARGS, 0, do_hdmitx,
	   "HDMITX sub-system",
	"hdmitx version:20200618\n"
	"hdmitx hpd\n"
	"    Detect hdmi rx plug-in\n"
	"hdmitx output [list | FORMAT | bist PATTERN]\n"
	"    list: list support formats\n"
	"    FORMAT can be 720p60/50hz, 1080i60/50hz, 1080p60hz, etc\n"
	"       extend with 8bits/10bits, y444/y422/y420/rgb\n"
	"       such as 2160p60hz,10bits,y420\n"
	"    PATTERN: can be as: line, dot, off, or 1920(width)\n"
	"hdmitx blank [0|1]\n"
	"    1: output blank  0: output normal\n"
	"hdmitx clkmsr\n"
	"    show hdmitx clocks\n"
	"hdmitx off\n"
	"    Turn off hdmitx output\n"
	"hdmitx info\n"
	"    current mode info\n"
	"hdmitx edid\n"
	"    Read and decode HDMI RX EDID\n"
	"hdmitx rx_det\n"
	"    Auto detect if RX is FBC and set outputmode\n"
);

struct hdr_info *hdmitx_get_rx_hdr_info(void)
{
	struct hdmitx_dev *hdev = get_hdmitx21_device();

	return &hdev->RXCap.hdr_info;
}

static int do_list_dsc_mode(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
#ifdef CONFIG_AML_DSC_ENC
	dsc_enc_cap_show();
#endif
	return 0;
}

static int do_dsc_debug(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
#ifdef CONFIG_AML_DSC_ENC
	dsc_debug(argc - 1, argv + 1);
#endif
	return 0;
}

static cmd_tbl_t cmd_dsc_sub[] = {
	U_BOOT_CMD_MKENT(list_mode, 1, 1, do_list_dsc_mode, "", ""),
	U_BOOT_CMD_MKENT(dbg, 20, 1, do_dsc_debug, "", ""),
};

static int do_dsc_enc(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	cmd_tbl_t *c;

	if (argc < 2)
		return cmd_usage(cmdtp);

	argc--;
	argv++;

	c = find_cmd_tbl(argv[0], &cmd_dsc_sub[0], ARRAY_SIZE(cmd_dsc_sub));

	if (c)
		return  c->cmd(cmdtp, flag, argc, argv);
	else
		return cmd_usage(cmdtp);
}

U_BOOT_CMD(dsc, CONFIG_SYS_MAXARGS, 0, do_dsc_enc,
	   "dsc cmd",
	   "dsc help function\n"
	   "dsc dbg state\n"
	   "    dump dsc status\n"
	   "dsc dbg dump_reg\n"
	   "    dump dsc registers and venc registers\n"
	   "dsc dbg read addr\n"
	   "    read dsc asic register\n"
	   "dsc dbg write addr value\n"
	   "    write dsc asic register\n"
	   "dsc dbg rst_dsc\n"
	   "    reset dsc enc\n"
	   "dsc list_mode\n"
	   "    show supported dsc encode mode list\n"
);
