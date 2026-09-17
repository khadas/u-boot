// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <asm/io.h>
#include <malloc.h>
#include <errno.h>
#include <env.h>
#include <fdt_support.h>
#include <linux/libfdt.h>
#include <amlogic/cpu_id.h>
#include <asm/amlogic/arch/secure_apb.h>
#include <asm/amlogic/arch/pinctrl_init.h>
#include <asm/amlogic/arch-a9/pwr_ctrl.h>
#include <linux/sizes.h>
#include <asm-generic/gpio.h>
#include <dm.h>
#include <amlogic/aml_v3_burning.h>
#include <amlogic/aml_v2_burning.h>
#include <linux/mtd/partitions.h>

#include <asm/amlogic/arch/bl31_apis.h>
#include <amlogic/aml_mtd.h>
#include <asm-generic/u-boot.h>
#include <command.h>
#include <amlogic/board.h>
#include <amlogic/aml_mmc.h>

#ifdef CONFIG_AML_VPU
#include <amlogic/media/vpu/vpu.h>
#endif
#ifdef CONFIG_AML_VPP
#include <amlogic/media/vpp/vpp.h>
#endif
#ifdef CONFIG_AML_HDMITX21
#include <amlogic/media/vout/hdmitx21/hdmitx_module.h>
#endif
#ifdef CONFIG_AML_CVBS
#include <amlogic/media/vout/aml_cvbs.h>
#endif
#ifdef CONFIG_AMLOGIC_AMFC
#include <amlogic/amfc.h>
#endif
#ifdef CONFIG_AML_eDPTX
#include <amlogic/media/vout/eDPTX/eDPTX_export.h>
#endif
#ifdef CONFIG_AMLOGIC_DPTX_DRIVER
#include <amlogic/media/vout/meson_tx_connector/dptx_common/dptx_module.h>
#endif
#include <amlogic/storage.h>
#include <image.h>

// copied from cmd/amlogic/cmd_car_param.c. keep the same value;
#define CAR_FREERTOS_SHARED_MEM_ADDR 0x80001100
#define XEN_FDT_ADDR	0x04e00000
static uint64_t rtos_load_addr;
static uint64_t rtos_image_size;
static uint64_t xen_load_addr;

DECLARE_GLOBAL_DATA_PTR;

void sys_led_init(void)
{
}

int serial_set_pin_port(unsigned long port_base)
{
	return 0;
}

int dram_init(void)
{
	gd->ram_size = (readl(SYSCTRL_SEC_STATUS_REG4) & ~0xfffffUL) << 4;
	return 0;
}

/* secondary_boot_func
 * this function should be write with asm, here, is only for compiling pass
 */
__weak void secondary_boot_func(void)
{
}

int board_eth_init(bd_t *bis)
{
	return 0;
}

int active_clk(void)
{
	struct udevice *clk = NULL;
	int err;

	err = uclass_get_device_by_name(UCLASS_CLK, "xtal-clk", &clk);
	if (err) {
		pr_err("Can't find xtal-clk clock (%d)\n", err);
		return err;
	}
	err = uclass_get_device_by_name(UCLASS_CLK, "clock-controller@0", &clk);
	if (err) {
		pr_err("Can't find clock-controller@0 clock (%d)\n", err);
		return err;
	}

	return 0;
}

#ifdef CONFIG_AML_HDMITX20
static void hdmitx_set_hdmi_5v(void)
{
	/*Power on VCC_5V for HDMI_5V */
}
#endif
void board_init_mem(void)
{
	/* config bootm low size, make sure whole dram/psram space can be used */
	phys_size_t ram_size;
	char *env_tmp;

	env_tmp = env_get("bootm_size");
	if (!env_tmp) {
		ram_size =
		    ((readl(SYSCTRL_SEC_STATUS_REG4) & 0xFFF00000) << 4) >
		    0xe0000000 ? 0xe0000000 : ((readl(SYSCTRL_SEC_STATUS_REG4) & 0xFFF00000) << 4);
		env_set_hex("bootm_low", 0);
		env_set_hex("bootm_size", ram_size);
	}
}

int board_load_xen(void)
{
	int rc;
	image_header_t imghd;
	uint64_t loadaddr;
	uint32_t imagesize;
	char *slot_name;
	char partName[20] = {0};

	//if hibernate boot, just finish xen
	// if (hibernate_boot_check() == 0) {
	// 	printf("xen will not work because hibernate\n");
	// 	return 0;
	// }

	slot_name = env_get("slot-suffixes");
	if (strcmp(slot_name, "0") == 0)
		strcpy((char *)partName, "hypervisor_a");
	else if (strcmp(slot_name, "1") == 0)
		strcpy((char *)partName, "hypervisor_b");

	printf("xen_partName = %s\n", partName);
	rc = store_read(partName, 0, sizeof(imghd), (unsigned char *)&imghd);
	if (rc) {
		printf("Fail to read from part[hypervisor] at offset 0\n");
		return __LINE__;
	}

	if (strcmp((char *)imghd.ih_name, "xen") || imghd.ih_size == 0)
		return __LINE__;

	loadaddr = (imghd.ih_load & 0x000000FFU) << 24 | (imghd.ih_load & 0x0000FF00U) << 8 |
		(imghd.ih_load & 0x00FF0000U) >> 8 | (imghd.ih_load & 0xFF000000U) >> 24;
	imagesize = (imghd.ih_size & 0x000000FFU) << 24 | (imghd.ih_size & 0x0000FF00U) << 8 |
		(imghd.ih_size & 0x00FF0000U) >> 8 | (imghd.ih_size & 0xFF000000U) >> 24;

	printf("xen run addr:0x%08llx size=%d\n", loadaddr, imagesize);
	store_read(partName, 0, imagesize + sizeof(imghd), (unsigned char *)loadaddr);
	memmove((unsigned char *)loadaddr, (unsigned char *)(loadaddr + sizeof(imghd)), imagesize);

	flush_cache(loadaddr, imagesize);
	xen_load_addr = loadaddr;

	return 0;
}

extern void usb_power_init(void);
int board_init(void)
{
	printf("board init\n");

#ifdef CONFIG_AML_HDMITX21
	hdmitx21_chip_type_init(MESON_CPU_ID_A9);
	hdmitx21_init();
#endif
#ifdef CONFIG_AMLOGIC_DPTX_DRIVER
	dptx_init();
#endif

#if 0
	run_command("startdsp 0 0x300a0000 0", 0);
	printf("dsp start!\n");
	while (1)
		;
#endif

#if !defined(CONFIG_PXP_DDR)	//bypass below operations for pxp
	aml_set_bootsequence(0);
	//Please keep try usb boot first in board_init,
	//as other init before usb may cause burning failure
	pinctrl_devices_active(PIN_CONTROLLER_NUM);

#ifdef CONFIG_AMLOGIC_AMFC
	amfc_init();
#endif

#if defined(CONFIG_AML_V3_FACTORY_BURN) && defined(CONFIG_AML_V3_USB_TOOl)
	if ((readl(SYSCTRL_SEC_STICKY_REG2) != 0x1b8ec003) &&
	    (readl(SYSCTRL_SEC_STICKY_REG2) != 0x1b8ec004)) {
		aml_v3_factory_usb_burning(0, gd->bd);
		//
	}
#endif //#if defined(CONFIG_AML_V3_FACTORY_BURN) && defined(CONFIG_AML_V3_USB_TOOl)
	usb_power_init();

#endif // #if !defined(CONFIG_PXP_DDR) //bypass below operations for pxp

	return 0;
}


int board_boot_freertos(void)
{
	int rc;
	image_header_t imghd;
	uint64_t loadaddr;
	uint32_t imagesize;
	char *slot_name;
	char partName[20] = {0};
	//IRtosParam *car_param = NULL;
	// char *car_mem_addr = env_get("car_mem_addr");

	//if hibernate boot, just finish rtos
	// if (hibernate_boot_check() == 0) {
	// 	printf("freertos will not work because hibernate\n");
	// 	return 0;
	// }

	slot_name = env_get("slot-suffixes");
	if (strcmp(slot_name, "0") == 0)
		strcpy((char *)partName, "freertos_a");
	else if (strcmp(slot_name, "1") == 0)
		strcpy((char *)partName, "freertos_b");

	printf("freertos_partName = %s\n", partName);
	rc = store_read(partName, 0, sizeof(imghd), (unsigned char *)&imghd);
	if (rc) {
		printf("Fail to read from part[freertos] at offset 0\n");
		return __LINE__;
	}

	if (strcmp((char *)imghd.ih_name, "rtos") || imghd.ih_size == 0)
		return __LINE__;

	loadaddr = (imghd.ih_load & 0x000000FFU) << 24 | (imghd.ih_load & 0x0000FF00U) << 8 |
		(imghd.ih_load & 0x00FF0000U) >> 8 | (imghd.ih_load & 0xFF000000U) >> 24;
	imagesize = (imghd.ih_size & 0x000000FFU) << 24 | (imghd.ih_size & 0x0000FF00U) << 8 |
		(imghd.ih_size & 0x00FF0000U) >> 8 | (imghd.ih_size & 0xFF000000U) >> 24;

	printf("freertos run addr:0x%08llx size=%d\n", loadaddr, imagesize);
	store_read(partName, 0, imagesize + sizeof(imghd), (unsigned char *)loadaddr);
	memmove((unsigned char *)loadaddr, (unsigned char *)(loadaddr + sizeof(imghd)), imagesize);
	// run_command("read_car_params ${car_mem_addr}", 0);

	// if (car_mem_addr)
	// 	car_param = (IRtosParam *)CAR_FREERTOS_SHARED_MEM_ADDR;

	// if (max96722_connect_check() == 0) {
	// 	max96722_init_part2();
	// 	// set car_param cam num is CAM_96722 2
	// 	if (car_param)
	// 		car_param->cam_num = 2;
	// } else {
	// 	printf("error - 96722 not detect!");
	// }

	flush_cache(loadaddr, imagesize);
	if (env_get_ulong("debug_rtos", 10, 0) == 1)
		power_core_for_freetos(0x06, loadaddr);

	rtos_load_addr = loadaddr;
	rtos_image_size = imagesize;

	return 0;
}

struct ddr_savedparams {
	u8 d1[16];
	u32 data[2048 / 4 - 16 / 4 - 32 / 4];
	u8 d2[32];
};

static void ddr_save_fastboot_para(void)
{
	unsigned long addr = 0x2000000UL;

	if (IS_ENABLED(CONFIG_DDR_FASTBOOT)) {
		if (!memcmp((void *)addr, "DDRPARAMS", 8)) { // match tag
			store_ddr_save_fastboot_para(sizeof(struct ddr_savedparams),
						     (void *)(addr + 8));
			printf("Saved ddr fastboot\n");
			run_command("reset", 0);
		}
	}
}

extern void usb_typec_chip_scan(void);

int board_late_init(void)
{
	printf("board late init\n");
	env_set("defenv_para", "-c");
	if (env_get_ulong("default_env", 10, 0))
		env_set("defenv_para", "-c0"); //andr factory reset or factory burn
	aml_board_late_init_front(NULL);
	pwr_ctrl_psci_smc(PDID_AUDIO, PWR_ON);// power on audio domain for dsp audio
	run_command("read_dsp 0x30000000 dspboota.bin", 0);
	run_command("startdsp 0 0x30000000 0", 0);
	ddr_save_fastboot_para();

#ifdef CONFIG_PXP_EMULATOR
	return 0;
#endif

#ifdef CONFIG_AML_VPU
	vpu_probe();
#endif
#ifdef CONFIG_AML_VPP
	vpp_init();
#endif

	aml_board_display_env_handler();

	int ret;
	uint8_t i;
	const char * const disp_drv[] = {
#ifdef CONFIG_AML_eDPTX
		"/eDPTX0", "/eDPTX1",
#endif
#ifdef CONFIG_AML_LCD
		"/lcd", "/lcd1",
#endif
#ifdef CONFIG_AML_BACKLIGHT
		"/backlight", "/backlight1",
#endif
	};
	struct udevice *_dev[ARRAY_SIZE(disp_drv)];

	run_command("mw 0xfe000378 0x701", 0);
	for (i = 0; i < ARRAY_SIZE(disp_drv); i++) {
		ret = uclass_get_device_by_of_path(UCLASS_MISC, disp_drv[i], &_dev[i]);
		if (ret)
			printf("device %s [%d]\n", disp_drv[i], ret);
	}

#ifdef CONFIG_AML_CVBS
	cvbs_init();
#endif

#ifdef CONFIG_HDMITX_ONLY
	env_set("panel_type", "eDP_0");
	env_set("connector0_type", "HDMI-A-A");
	env_set("outputmode", "1080p60hz");
#endif
	/* run before freertos, so display is ready for RTOS */
	run_command("run init_display", 0);

	/* dual / hdmitx-only build does not bring up freertos */
#if !defined(CONFIG_BOARD_COMPILE_DUAL) && !defined(CONFIG_HDMITX_ONLY)
	// load xen image
	board_load_xen();
	board_boot_freertos();
#endif
	usb_typec_chip_scan();

	aml_board_late_init_tail(NULL);

	return 0;
}

phys_size_t get_effective_memsize(void)
{
	// >>16 -> MB, <<20 -> real size, so >>16<<20 = <<4
#if defined(CONFIG_SYS_MEM_TOP_HIDE)
	return ((readl(SYSCTRL_SEC_STATUS_REG4) & 0xFFF00000UL) << 4) > 0xe0000000UL ? 0xe0000000UL :
	    ((readl(SYSCTRL_SEC_STATUS_REG4) & 0xFFF00000UL) << 4) - CONFIG_SYS_MEM_TOP_HIDE;
#else
	return ((readl(SYSCTRL_SEC_STATUS_REG4) & 0xFFF00000UL) << 4) > 0xe0000000UL ? 0xe0000000UL :
	    ((readl(SYSCTRL_SEC_STATUS_REG4) & 0xFFF00000UL) << 4);
#endif /* CONFIG_SYS_MEM_TOP_HIDE */
}

int mach_cpu_init(void)
{
	//printf("\nmach_cpu_init\n");
	return 0;
}

int ft_board_setup(void *blob, bd_t *bd)
{
	/* eg: bl31/32 rsv */
	return 0;
}

/* partition table for spinor flash */
#ifdef CONFIG_SPI_FLASH
static const struct mtd_partition spiflash_partitions[] = {
	{
	 .name = "env",
	 .offset = 0,
	 .size = 1 * SZ_256K,
	  },
	{
	 .name = "dtb",
	 .offset = 0,
	 .size = 1 * SZ_256K,
	  },
	{
	 .name = "boot",
	 .offset = 0,
	 .size = 2 * SZ_1M,
	  },
	/* last partition get the rest capacity */
	{
	 .name = "user",
	 .offset = MTDPART_OFS_APPEND,
	 .size = MTDPART_SIZ_FULL,
	}
};

const struct mtd_partition *get_spiflash_partition_table(int *partitions)
{
	*partitions = ARRAY_SIZE(spiflash_partitions);
	return spiflash_partitions;
}
#endif /* CONFIG_SPI_FLASH */

struct rsv_part rsv_partitions[] = {
#ifndef CONFIG_ENV_IS_IN_NAND
	{ ENV_NAND_MAGIC, 0, MTD_RSV_ENV_BLOCK_CNT, CONFIG_ENV_SIZE },
#endif
	{ KEY_NAND_MAGIC, 0, MTD_RSV_KEY_BLOCK_CNT, MTD_RSV_KEY_SIZE },
#ifndef CONFIG_DTB_BIND_KERNEL
	{ DTB_NAND_MAGIC, 0, MTD_RSV_DTB_BLOCK_CNT, MTD_RSV_DTB_SIZE },
#endif
};

struct rsv_part *get_mtd_rsv_partition(void)
{
	return rsv_partitions;
}

int get_mtd_rsv_partition_count(void)
{
	/* bbt is mandatory, so add one  */
	return ARRAY_SIZE(rsv_partitions) + 1;
}
#ifdef CONFIG_MESON_NFC
static struct mtd_partition normal_partition_info[] = {
	{
	 .name = BOOT_BL2E,
	 .offset = 0,
	 .size = 0,
	  },
	{
	 .name = BOOT_BL2X,
	 .offset = 0,
	 .size = 0,
	  },
	{
	 .name = BOOT_DDRFIP,
	 .offset = 0,
	 .size = 0,
	  },
	{
	 .name = BOOT_DEVFIP,
	 .offset = 0,
	 .size = 0,
	  },
	{
	 .name = "logo",
	 .offset = 0,
	 .size = 2 * SZ_1M,
	  },
	{
	 .name = "recovery",
	 .offset = 0,
	 .size = 16 * SZ_1M,
	  },
	{
	 .name = "boot",
	 .offset = 0,
	 .size = 16 * SZ_1M,
	  },
	{
	 .name = "system",
	 .offset = 0,
	 .size = 64 * SZ_1M,
	  },
/* last partition get the rest capacity */
	{
	 .name = "data",
	 .offset = MTDPART_OFS_APPEND,
	 .size = MTDPART_SIZ_FULL,
	  },
};

struct mtd_partition *get_aml_mtd_partition(void)
{
	return normal_partition_info;
}

int get_aml_partition_count(void)
{
	return ARRAY_SIZE(normal_partition_info);
}

#endif

/* partition table */
/* partition table for spinand flash */
#if (defined(CONFIG_SPI_NAND) || defined(CONFIG_MTD_SPI_NAND))
static const struct mtd_partition spinand_partitions[] = {
	{
	 .name = "logo",
	 .offset = 0,
	 .size = 2 * SZ_1M,
	  },
	{
	 .name = "recovery",
	 .offset = 0,
	 .size = 16 * SZ_1M,
	  },
	{
	 .name = "boot",
	 .offset = 0,
	 .size = 16 * SZ_1M,
	  },
	{
	 .name = "system",
	 .offset = 0,
	 .size = 64 * SZ_1M,
	  },
	/* last partition get the rest capacity */
	{
	 .name = "data",
	 .offset = MTDPART_OFS_APPEND,
	 .size = MTDPART_SIZ_FULL,
	}
};

const struct mtd_partition *get_spinand_partition_table(int *partitions)
{
	*partitions = ARRAY_SIZE(spinand_partitions);
	return spinand_partitions;
}
#endif /* CONFIG_SPI_NAND */

#ifdef CONFIG_MULTI_DTB
int checkhw(char *name)
{
	char dtb_name[64] = { 0 };
	ulong ddr_size = (readl(SYSCTRL_SEC_STATUS_REG4) & ~0xfffffUL) << 4;
	unsigned int hw_id = ((readl(SYSCTRL_SEC_STATUS_REG4) >> 8) & 0xff);

	/*
	 * Match amlogic-dt-id from kernel dts:
	 *   car:      a9_a311y3_by401-{8,16}g-car[-v1]
	 *   car dual: a9_a311y3_by401-{8,16}g-c-d[-v1]  (-c car, -d dual)
	 *   hdmi:     a9_a311y3_by401-{4,8,16}g-hdmi / -h-v1
	 */
	if (hw_id == 1) {
#ifdef CONFIG_HDMITX_ONLY
		switch (ddr_size) {
		case 0x100000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-4g-h-v1\0");
			break;
		case 0x200000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-8g-h-v1\0");
			break;
		case 0x400000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-16g-h-v1\0");
			break;
		default:
			strcpy(dtb_name, "a9_a311y3_by401-8g-h-v1\0");
			break;
		}
#elif defined(CONFIG_BOARD_COMPILE_DUAL)
		switch (ddr_size) {
		case 0x200000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-8g-c-d-v1\0");
			break;
		case 0x400000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-16g-c-d-v1\0");
			break;
		default:
			strcpy(dtb_name, "a9_a311y3_by401-8g-c-d-v1\0");
			break;
		}
#else
		switch (ddr_size) {
		case 0x200000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-8g-car-v1\0");
			break;
		case 0x400000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-16g-car-v1\0");
			break;
		default:
			strcpy(dtb_name, "a9_a311y3_by401-8g-car-v1\0");
			break;
		}
#endif
	} else {
#ifdef CONFIG_HDMITX_ONLY
		switch (ddr_size) {
		case 0x100000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-4g-hdmi\0");
			break;
		case 0x200000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-8g-hdmi\0");
			break;
		case 0x400000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-16g-hdmi\0");
			break;
		default:
			strcpy(dtb_name, "a9_a311y3_by401-8g-hdmi\0");
			break;
		}
#elif defined(CONFIG_BOARD_COMPILE_DUAL)
		switch (ddr_size) {
		case 0x200000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-8g-c-d\0");
			break;
		case 0x400000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-16g-c-d\0");
			break;
		default:
			strcpy(dtb_name, "a9_a311y3_by401-8g-c-d\0");
			break;
		}
#else
		switch (ddr_size) {
		case 0x200000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-8g-car\0");
			break;
		case 0x400000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-16g-car\0");
			break;
		default:
			strcpy(dtb_name, "a9_a311y3_by401-8g-car\0");
			break;
		}
#endif
	}
	strcpy(name, dtb_name);
	env_set("aml_dt", dtb_name);
	return 0;
}
#endif

const char *const _env_args_reserve_[] = {
	"lock",
	"upgrade_step",
	"bootloader_version",

	NULL			//Keep NULL be last to tell END
};

int __attribute__((weak)) mmc_initialize(bd_t *bis)
{
	return 0;
}

//int __attribute__((weak)) do_bootm(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
//{
//	return 0;
//}

void __attribute__((weak)) set_working_fdt_addr(ulong addr)
{
}

//int __attribute__((weak)) ofnode_read_u32_default(ofnode node, const char *propname, u32 def)
//{
//	return 0;
//}

void __attribute__((weak)) md5_wd(unsigned char *input, int len, unsigned char output[16],
				  unsigned int chunk_sz)
{
}

/*
 * The domain topology below used to be generated at runtime. Keep the old
 * implementation out of the build while the static description lives in
 * vendor/amlogic_car/hypervisor/dts/venus.dts.
 */
static int set_xen_image_reg(void *xen_fdt, const char *path,
			     uint64_t load_addr, uint64_t image_size)
{
	uint64_t reg[] = {
		cpu_to_fdt64(load_addr),
		cpu_to_fdt64(image_size),
	};
	int node_offset;
	int err;

	node_offset = fdt_path_offset(xen_fdt, path);
	if (node_offset < 0) {
		printf("failed to find Xen image node %s: %s\n",
		       path, fdt_strerror(node_offset));
		return node_offset;
	}

	err = fdt_setprop(xen_fdt, node_offset, "reg", reg, sizeof(reg));
	if (err < 0)
		printf("failed to set Xen image %s reg: %s\n",
		       path, fdt_strerror(err));

	return err;
}

static int set_android_bootargs(void *xen_fdt)
{
	const char *bootargs;
	int node_offset;
	int err;

	bootargs = env_get("bootargs");
	if (!bootargs) {
		printf("Android bootargs is not set\n");
		return 0;
	}

	node_offset = fdt_path_offset(
		xen_fdt, "/chosen/domu-android/kernel-module@0");
	if (node_offset < 0) {
		printf("failed to find Android kernel node: %s\n",
		       fdt_strerror(node_offset));
		return node_offset;
	}

	err = fdt_setprop_string(xen_fdt, node_offset, "bootargs", bootargs);
	if (err < 0)
		printf("failed to set Android bootargs: %s\n", fdt_strerror(err));

	return err;
}

int add_rtos_domain(void *xen_fdt, int chosen_offset)
{
	(void)chosen_offset;

	return set_xen_image_reg(xen_fdt, "/chosen/domu-freertos/rtos@0",
				 rtos_load_addr, rtos_image_size);
}

int add_android_domain(void *xen_fdt, int chosen_offset)
{
	int err;

	(void)chosen_offset;

	err = set_android_bootargs(xen_fdt);
	if (err < 0)
		return err;

	err = set_xen_image_reg(xen_fdt,
				"/chosen/domu-android/kernel-module@0",
				images.os.load, images.os.load_len);
	if (err < 0)
		return err;

	err = set_xen_image_reg(xen_fdt,
				"/chosen/domu-android/rd-module@0",
				images.initrd_start,
				images.initrd_end - images.initrd_start);
	if (err < 0)
		return err;

	return set_xen_image_reg(xen_fdt,
				 "/chosen/domu-android/dt-module@0",
				 (uint64_t)images.ft_addr, images.ft_len);
}
/*
 * xen_trampoline - Trampoline function, used as images.ep
 *
 * U-Boot's boot_jump_linux ultimately calls images.ep with AArch64 calling convention:
 *   kernel_entry(images->ft_addr, NULL, NULL, NULL)
 * That is:
 *   x0 = Linux kernel DTB address (i.e. images.ft_addr)
 *   x1 = x2 = x3 = 0
 *
 * This function intercepts the execution flow, performs the final Xen FDT
 * patching, and then jumps to the real Xen entry point.
 *
 * Design notes:
 * - By the time board_preboot_os runs, ft_board_setup has already built the xen.dtb,
 *   but the Linux DTB address (ft_addr) is not finalized until boot_jump_linux.
 * - Using a trampoline for the final patch ensures Xen receives the correct
 *   and final Linux DTB address.
 */
static unsigned long g_xen_real_entry; /* Stores the real Xen entry address */

static void xen_trampoline(void *linux_fdt_addr, void *res0, void *res1, void *res2)
{
	void *xen_fdt = (void *)XEN_FDT_ADDR;
	void (*xen_entry)(void *fdt, void *r1, void *r2, void *r3);
	int   chosen_offset;
	int err;

	printf("%s: entered, linux_fdt=%p, xen_entry=0x%lx\n",
	       __func__, linux_fdt_addr, g_xen_real_entry);
	printf("%s: xen_fdt=%p\n", __func__, xen_fdt);

	err = fdt_check_header(xen_fdt);
	if (err < 0) {
		printf("%s: fdt check failed: %s\n", __func__, fdt_strerror(err));
		return;
	}

	/* Domain topology must already be present in venus.dtb. */
	chosen_offset = fdt_path_offset(xen_fdt, "/chosen");
	if (chosen_offset < 0) {
		printf("failed to find chosen node: %s\n", fdt_strerror(chosen_offset));
		return;
	}

	// Update the RTOS image address and size in the static domain description.
	err = add_rtos_domain(xen_fdt, chosen_offset);
	if (err < 0)
		return;

	// Update Android kernel, ramdisk and Linux DT image address/size.
	err = add_android_domain(xen_fdt, chosen_offset);
	if (err < 0)
		return;

	/* 3. Jump to the real Xen entry (AArch64 convention: x0 = Xen DTB address) */
	printf("%s: jumping to Xen @ 0x%lx with DTB @ %p\n",
	       __func__, g_xen_real_entry, xen_fdt);
	xen_entry = (void (*)(void *, void *, void *, void *))g_xen_real_entry;
	xen_entry(xen_fdt, 0, 0, 0);

	/* should never reach here */
	printf("%s: ERROR - returned from Xen!\n", __func__);
	while (1)
		;
}

void board_preboot_os(void)
{
	//
	//return;

	/* 1. Check whether to redirect to Hypervisor based on xen_load_addr */
	if (xen_load_addr != 0) {
		/* 2. Get Hypervisor entry point (address where it was loaded) */
		unsigned long hyp_entry = xen_load_addr;

		/* 3. Get Hypervisor specific DTB address */
		/* This address is defined by XEN_FDT_ADDR */
		unsigned long hyp_dtb_addr = XEN_FDT_ADDR;

		if (hyp_entry && hyp_dtb_addr) {
			printf("Mercury: Redirecting boot to Hypervisor via trampoline...\n");
			printf("Mercury: Real Xen Entry Point = 0x%lx\n", hyp_entry);
			printf("Mercury: Xen FDT Address      = 0x%lx\n", hyp_dtb_addr);

			/* 4. Activate the Trampoline mechanism
			 *
			 * Design:
			 *  - boot_jump_linux calls kernel_entry(images.ft_addr, NULL, NULL, NULL)
			 *  - We set images.ep = xen_trampoline, so boot_jump_linux executes
			 *    the trampoline first
			 *  - The trampoline's first argument (x0) receives images.ft_addr
			 *    (the Linux DTB address)
			 *  - The trampoline patches the Xen FDT with this address, then
			 *    jumps to the real Xen entry
			 *  - images.ft_addr is kept pointing to the Linux kernel DTB
			 *    (not changed to Xen FDT), so boot_jump_linux passes the
			 *    final real Linux DTB to the trampoline
			 */
			g_xen_real_entry = hyp_entry;           /* Save real Xen entry */
			images.ep = (ulong)xen_trampoline;      /* Replace entry with trampoline */

			/* images.ft_addr stays pointing to the final Linux DTB.
			 * Reason: boot_jump_linux passes images.ft_addr as x0 to images.ep,
			 * i.e. to xen_trampoline, which will pass the Xen FDT address
			 * to the real Xen entry on its own.
			 */
		} else {
			printf("Mercury: Hypervisor entry or DTB address missing!\n");
		}
	}

	/* After returning, the control flow goes back to common/bootm_os.c,
	 * and then do_bootm_linux is called, which will jump based on our modified images.
	 */
}
