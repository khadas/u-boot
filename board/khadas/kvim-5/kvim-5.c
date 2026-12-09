// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2026 Khadas Technology Co.,Ltd. All rights reserved.
 */

#include <asm/io.h>
#include <malloc.h>
#include <errno.h>
#include <env.h>
#include <env_internal.h>
#include <fdt_support.h>
#include <fdtdec.h>
#include <i2c.h>
#include <linux/libfdt.h>
#include <amlogic/cpu_id.h>
#include <asm/amlogic/arch/secure_apb.h>
#include <asm/amlogic/arch-a9/romboot.h>
#include <asm/amlogic/arch/pinctrl_init.h>
#include <asm/amlogic/arch/i3c_init.h>
#include <linux/sizes.h>
#include <asm-generic/gpio.h>
#include <dm.h>
#include <usb/tcpm.h>
#include <amlogic/aml_v3_burning.h>
#include <amlogic/aml_v2_burning.h>
#include <linux/mtd/partitions.h>
#include <linux/delay.h>
#include <asm/amlogic/arch/bl31_apis.h>
#include <amlogic/aml_mtd.h>
#include <asm-generic/u-boot.h>
#include <command.h>
#include <amlogic/board.h>
#include <amlogic/aml_mmc.h>
#include <amlogic/media/vout/aml_vout.h>

#ifdef CONFIG_AML_VPU
#include <amlogic/media/vpu/vpu.h>
#endif
#ifdef CONFIG_AML_VPP
#include <amlogic/media/vpp/vpp.h>
#endif
#ifdef CONFIG_AML_HDMITX21
#include <amlogic/media/vout/hdmitx21/hdmitx_module.h>
#include <amlogic/media/vout/hdmitx21/hdmitx_ext.h>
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

DECLARE_GLOBAL_DATA_PTR;

#if IS_ENABLED(CONFIG_TYPEC_HUSB311)
static struct udevice *boot_pd;
#endif

#define VIM5_AO_GPIOD_PINMUX_REG	0xffa0400c

#ifndef CONFIG_ENV_IS_NOWHERE
static int kvim_5_env_nowhere_init(void)
{
	gd->env_valid = ENV_INVALID;

	return 0;
}

static int kvim_5_env_nowhere_load(void)
{
	env_set_default(NULL, 0);
	gd->env_valid = ENV_INVALID;

	return 0;
}

U_BOOT_ENV_LOCATION(kvim_5_nowhere) = {
	.location	= ENVL_NOWHERE,
	.init		= kvim_5_env_nowhere_init,
	.load		= kvim_5_env_nowhere_load,
	ENV_NAME("nowhere")
};
#endif

enum env_location env_get_location(enum env_operation op, int prio)
{
	(void)op;

	if (prio)
		return ENVL_UNKNOWN;

	if (board_get_bootid() == BOOT_ID_SDCARD)
		return ENVL_NOWHERE;

	return ENVL_STORAGE;
}

static void vim5_clear_gpiod8_11_pinmux(void)
{
	unsigned int val = readl(VIM5_AO_GPIOD_PINMUX_REG);
	unsigned int new_val = val & ~0xffff;

	if (new_val == val)
		return;

	writel(new_val, VIM5_AO_GPIOD_PINMUX_REG);
	printf("vim5: clear GPIOD8-D11 pinmux residue: 0x%08x -> 0x%08x\n",
	       val, new_val);
}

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

extern void usb_power_init(void);
int board_init(void)
{
	vim5_clear_gpiod8_11_pinmux();
	printf("board init\n");

	// apb2 2000M
	// writel(0xfe000378, 0x701);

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
#if IS_ENABLED(CONFIG_TYPEC_HUSB311)
	/* I2C0 is available now. Start PD before autoboot and USB enumeration. */
	if (uclass_get_device_by_driver(UCLASS_TCPM, DM_DRIVER_GET(husb311), &boot_pd))
		printf("HUSB311 unavailable; continuing boot\n");
	else
		husb311_start_polling(boot_pd);
#endif
	i3c_devices_active(I3C_HOST_NUM);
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

	run_command("gpio clear GPIOA_8", 0); // pcie reset-gpio
	run_command("gpio set GPIOA_18", 0);// 5G reset
	mdelay(500);
	run_command("gpio clear GPIOA_18", 0);// 5G reset
	mdelay(500);

	// FAN testing
	run_command("i2c dev 0", 0);
	run_command("i2c mw 0x18 0x96 1", 0);

	// Setup PWR_HOLD to low
	run_command("gpio clear GPIOD_16", 0);

	return 0;
}

struct ddr_savedparams {
	u8 d1[16];
	u32 data[2048 / 4 - 16 / 4 - 32 / 4];
	u8 d2[32];
};

static void aml_u8_printf(unsigned char *p, int size)
{
	for (int i = 0; i < size; i++) {
		if (i % 16 == 0) {
			if (i)
				printf("\n");
			printf("%04x", i);
		}
		printf(" %02x", p[i]);
	}
	printf("\n");
}

static void ddr_save_fastboot_para(void)
{
	unsigned long addr = 0x2000000UL;

	if (IS_ENABLED(CONFIG_DDR_FASTBOOT)) {
		if (!memcmp((void *)addr, "DDRPARAMS", 8)) { // match tag
			store_ddr_save_fastboot_para(sizeof(struct ddr_savedparams),
						     (void *)(addr + 8));
			printf("Saved ddr fastboot\n");
			aml_u8_printf((void *)addr, sizeof(struct ddr_savedparams));
			run_command("reset", 0);
		}
	}
}

extern void usb_typec_chip_scan(void);

#if defined(CONFIG_AML_VOUT) && defined(CONFIG_AML_HDMITX21)
void board_vout_prepare(void)
{
	const void *fdt = (const void *)env_get_ulong("fdt_addr_r", 16, 0);
	unsigned short primary = vout_connector_check(0);
	const char *secondary = env_get("connector1_type");
	int node;

#if defined(CONFIG_AML_LCD) && defined(CONFIG_ARMV8_MULTIENTRY)
	const char *bootup_display = env_get("bootup_display");

	/* Avoid concurrent allocations during MIPI startup. */
	if ((primary & (CONNECTOR_DEV_MASK | CONNECTOR_SUB_DEV_MASK)) ==
	    (CONNECTOR_DEV_LCD | CONNECTOR_SUB_DEV_LCD_MIPI) &&
	    (!bootup_display || strcmp(bootup_display, "off")) &&
	    env_get_ulong("display_on_smp", 10, 0)) {
		if (env_set("display_on_smp", "0"))
			printf("Failed to disable SMP display initialization\n");
		else
			printf("MIPI: initialize display on boot CPU\n");
	}
#endif

	/* Only extend the default HDMI-A-A route; preserve other displays. */
	if (primary != CONNECTOR_DEV_HDMI)
		return;
	if (secondary && *secondary && strcmp(secondary, "DP-B"))
		return;

	/* Consult the loaded Linux DT, not U-Boot's unused DP controller. */
	if (!fdt || fdt_check_header(fdt))
		return;
	node = fdt_node_offset_by_compatible(fdt, -1, "amlogic, dptx-a9");
	if (node < 0 || !fdtdec_get_is_enabled(fdt, node) ||
	    fdtdec_get_int(fdt, node, "edp_usage", 0) ||
	    fdtdec_get_int(fdt, node, "dev_index", -1) != 1)
		return;

	/*
	 * Reserve a Linux DP route; this does not imply a connected monitor.
	 * Linux owns Type-C negotiation, EDID and link training. Do not invent
	 * a mode before reading EDID; there is no U-Boot stream to inherit.
	 */
	if (hdmitx_get_hpd_state_ext()) {
		env_set("connector1_type", "DP-B");
		env_set("outputmode2", "null");
		env_set("vout2_init", "disabled");
		printf("DP: reserve VOUT1 for Linux, keeping HDMI primary\n");
	} else {
		env_set("connector0_type", "DP-B");
		env_set("outputmode", "null");
		env_set("vout_init", "disabled");
		env_set("connector1_type", "");
		env_set("outputmode2", "none");
		env_set("vout2_init", "disabled");
		printf("DP: reserve VOUT0 for Linux, no HDMI sink\n");
	}
}
#endif

#ifdef CONFIG_AML_LCD
void board_lcd_detect(void)
{
	int ret = 0;
	int res = 0;
	u8 value = 0;
	uchar linebuf[1];
	struct udevice *bus;
	struct udevice *dev;

	ret = uclass_get_device_by_seq(UCLASS_I2C, 2, &bus);
	if (ret) {
		printf("get i2c bus 2 failed: %d\n", ret);
		goto lcd_detect_done;
	}

	ret = i2c_get_chip(bus, 0x38, 1, &dev);
	if (!ret) {
		res = dm_i2c_read(dev, 0xA8, linebuf, 1);
		if (!res) {
			printf("TP05 id=0x%x\n", linebuf[0]);
			if (linebuf[0] == 0x51) {//old ts050
				env_set("panel_type", "mipi_0");
				env_set("connector0_type", "MIPI-A");
				env_set("connector1_type", "HDMI-A-B");
				value = 1;
				printf("panel_type : mipi_0\n");
			} else if (linebuf[0] == 0x79) {//new ts050
				env_set("panel_type", "mipi_2");
				env_set("connector0_type", "MIPI-A");
				env_set("connector1_type", "HDMI-A-B");
				value = 1;
				printf("panel_type : mipi_2\n");
			} else if (linebuf[0] == 0xc0) { /* TS047 module vendor ID */
				u8 chip_id[2];

				res = dm_i2c_read(dev, 0xa3, &chip_id[0], 1);
				if (!res)
					res = dm_i2c_read(dev, 0x9f, &chip_id[1], 1);
				if (!res && chip_id[0] == 0x82 && chip_id[1] == 0xc5) {
					env_set("panel_type", "mipi_3");
					env_set("connector0_type", "MIPI-A");
					env_set("connector1_type", "HDMI-A-B");
					value = 1;
					printf("panel_type : mipi_3 (TS047/FT8201P)\n");
				}
			}
		}
	}
	if (ret || res) {
		ret = i2c_get_chip(bus, 0x14, 1, &dev);
		if (!ret) {
			res = dm_i2c_read(dev, 0x9e, linebuf, 1);
			if (!res) {
				printf("TP10 id=0x%x\n", linebuf[0]);
				if (linebuf[0] == 0x00) {//TS101
					env_set("panel_type", "mipi_1");
					env_set("connector0_type", "MIPI-A");
					env_set("connector1_type", "HDMI-A-B");
					value = 1;
					printf("panel_type : mipi_1\n");
				}
			}
		}
	}

	if (!value) {
		env_set("connector0_type", "HDMI-A-A");
		env_set("connector1_type", "");

		printf("No MIPI LCD, set amhdmitx enc_idx and clk_source_idx to 0 in DTB.\n");
		run_command("fdt addr ${fdt_addr_r}; fdt resize 65536; fdt set /lcd status disabled;fdt set /lcd1 status disabled; fdt set /soc/bus@ffa00000/i2c@e200/gt9xx@14 status disabled; fdt set /soc/bus@ffa00000/i2c@e200/ft5336@38 status disabled; fdt set /amhdmitx enc_idx <0>; fdt set /amhdmitx clk_source_idx <0>;", 0);
	}

lcd_detect_done:
	env_set_ulong("lcd_exist", value);
	printf("lcd_exist : %d\n", value);
}
#endif /* CONFIG_AML_LCD */

int board_late_init(void)
{
	// Set boot source
	board_set_boot_source();

	printf("board late init\n");
	env_set("defenv_para", "-c boot_source");
	if (env_get_ulong("default_env", 10, 0))
		env_set("defenv_para", "-c0 boot_source"); //andr factory reset or factory burn

	if (!env_get("fdt_addr_r"))
		env_set("fdt_addr_r", "0x01000000");
	if (!env_get("fdtaddr"))
		env_set("fdtaddr", "0x01000000");
	if (!env_get("fdtfile"))
		env_set("fdtfile", "amlogic/" CONFIG_DEFAULT_DEVICE_TREE ".dtb");

	aml_board_late_init_front(NULL);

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

#ifdef CONFIG_AML_LCD
	board_lcd_detect();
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
	aml_board_late_init_tail(NULL);
	usb_typec_chip_scan();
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

#ifdef CONFIG_ARCH_FIXUP_FDT_MEMORY
static int kvim_5_fixup_memory(void *blob)
{
	/* DDR ranges on either side of the 512 MiB address hole. */
	u64 start[] = { 0, SZ_4G };
	u64 size[] = { SZ_4G - SZ_512M, 0 };
	phys_size_t ddr_size;
	int ret;

	if (fdt_node_check_compatible(blob, 0, "a9_a311y3_kvim-5"))
		return 0;

	ddr_size = (readl(SYSCTRL_SEC_STATUS_REG4) & ~0xfffffUL) << 4;
	switch (ddr_size) {
	case SZ_4G:
		size[1] = SZ_512M;
		break;
	case 2 * SZ_4G:
		size[1] = SZ_4G + SZ_512M;
		break;
	case 4 * SZ_4G:
		size[1] = 3 * SZ_4G;
		break;
	default:
		return 0;
	}

	ret = fdt_set_usable_memory(blob, start, size, ARRAY_SIZE(start));
	if (ret)
		return ret;

	printf("DDR %u GiB, Linux memory banks %u MiB + %u MiB\n",
	       (unsigned int)(ddr_size / SZ_1G),
	       (unsigned int)(size[0] / SZ_1M),
	       (unsigned int)(size[1] / SZ_1M));

	if (ddr_size == SZ_4G) {
		fdt64_t heap_gfx_size = cpu_to_fdt64(420 * SZ_1M);

		printf("DDR size is 4GB, optimize graphics memory.\n");
		do_fixup_by_path_string(blob, "/drm-subsystem", "pref_mode", "1080p");
		do_fixup_by_path(blob, "/reserved-memory/heap-gfx", "size",
				 &heap_gfx_size, sizeof(heap_gfx_size), 1);
	}

	return 0;
}
#endif

#ifdef CONFIG_AML_LCD
static void kvim_5_fixup_mipi(void *blob)
{
	static const u32 ts101_sizes[] = { 1920, 1200, 1920, 2400, 32 };
	static const u32 ts047_sizes[] = { 1280, 960, 1280, 1920, 32 };
	static const u32 ts050_sizes[] = { 1080, 1920, 1080, 3840, 32 };
	const char *goodix_path = "/soc/bus@ffa00000/i2c@e200/gt9xx@14";
	const char *focaltech_path = "/soc/bus@ffa00000/i2c@e200/ft5336@38";
	const char *lcd_exist, *panel_type;
	const u32 *sizes;
	fdt32_t fbdev_sizes[ARRAY_SIZE(ts050_sizes)];
	bool ts101, ts047;
	int i;

	if (fdt_node_check_compatible(blob, 0, "a9_a311y3_kvim-5"))
		return;

	lcd_exist = env_get("lcd_exist");
	if (!lcd_exist)
		return;

	if (!strcmp(lcd_exist, "0")) {
		printf("No MIPI LCD, set amhdmitx enc_idx and clk_source_idx to 0 in kernel DTB.\n");
		do_fixup_by_path_string(blob, "/lcd", "status", "disabled");
		do_fixup_by_path_string(blob, "/lcd1", "status", "disabled");
		if (fdt_path_offset(blob, goodix_path) >= 0)
			do_fixup_by_path_string(blob, goodix_path, "status", "disabled");
		if (fdt_path_offset(blob, focaltech_path) >= 0)
			do_fixup_by_path_string(blob, focaltech_path, "status", "disabled");
		do_fixup_by_path_u32(blob, "/amhdmitx", "enc_idx", 0, 1);
		do_fixup_by_path_u32(blob, "/amhdmitx", "clk_source_idx", 0, 1);
		return;
	}
	if (strcmp(lcd_exist, "1"))
		return;

	panel_type = env_get("panel_type");
	ts101 = panel_type && !strcmp(panel_type, "mipi_1");
	ts047 = panel_type && !strcmp(panel_type, "mipi_3");
	if (ts101)
		sizes = ts101_sizes;
	else if (ts047)
		sizes = ts047_sizes;
	else
		sizes = ts050_sizes;

	for (i = 0; i < ARRAY_SIZE(fbdev_sizes); i++)
		fbdev_sizes[i] = cpu_to_fdt32(sizes[i]);
	do_fixup_by_path(blob, "/drm-subsystem", "fbdev_sizes", fbdev_sizes,
			 sizeof(fbdev_sizes), 1);
	if (fdt_path_offset(blob, goodix_path) >= 0)
		do_fixup_by_path_string(blob, goodix_path, "status",
					ts101 ? "okay" : "disabled");
	if (fdt_path_offset(blob, focaltech_path) < 0)
		return;

	do_fixup_by_path_string(blob, focaltech_path, "status",
				ts101 ? "disabled" : "okay");

	if (ts047) {
		do_fixup_by_path_string(blob, focaltech_path, "compatible",
					"focaltech,ft8201");
		do_fixup_by_path_u32(blob, focaltech_path, "touchscreen-size-x", 1280, 1);
		do_fixup_by_path_u32(blob, focaltech_path, "touchscreen-size-y", 960, 1);
	}
}
#endif

int ft_board_setup(void *blob, bd_t *bd)
{
#ifdef CONFIG_ARCH_FIXUP_FDT_MEMORY
	int ret;

	ret = kvim_5_fixup_memory(blob);
	if (ret)
		return ret;
#endif
#ifdef CONFIG_AML_LCD
	kvim_5_fixup_mipi(blob);
#endif
#if IS_ENABLED(CONFIG_TYPEC_HUSB311)
	if (boot_pd)
		return husb311_fixup_contract(boot_pd, blob);
#endif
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
#else
		switch (ddr_size) {
		case 0x100000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-4g-v1\0");
			break;
		case 0x200000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-8g-v1\0");
			break;
		case 0x400000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-16g-v1\0");
			break;
		default:
			strcpy(dtb_name, "a9_a311y3_by401-8g-v1\0");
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
#else
		switch (ddr_size) {
		case 0x100000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-4g\0");
			break;
		case 0x200000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-8g\0");
			break;
		case 0x400000000UL:
			strcpy(dtb_name, "a9_a311y3_by401-16g\0");
			break;
		default:
			strcpy(dtb_name, "a9_a311y3_by401-8g\0");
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
