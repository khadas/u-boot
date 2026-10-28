// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2026 Amlogic, Inc. All rights reserved.
 *
 * poweroff_charge: low battery off mode charging for u-boot
 *
 * At cold boot, if usb plugged and battery soc/voltage low,
 * show lowpower logo with battery soc and keep charging, power
 * off when usb unplugged or battery full, any console key exits
 * to boot.
 */

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <command.h>
#include <env.h>
#include <linux/delay.h>
#include <amlogic/aml_charger.h>
#include <amlogic/aml_gauge.h>
#include <amlogic/pm.h>
#include <asm/gpio.h>

static unsigned int led_r;
static unsigned int led_g;
static unsigned int led_b;

#define GPIO_LED_R "GPIOY_9"
#define GPIO_LED_G "GPIOY_8"
#define GPIO_LED_B "GPIOY_7"

//#define POWEROFF_CHARGE_CAP_SHOW
#ifdef POWEROFF_CHARGE_CAP_SHOW
#include <cpu_func.h>
#include <malloc.h>
#include <amlogic/fb.h>
#endif //POWEROFF_CHARGE_CAP_SHOW

#define POWEROFF_CHARGE_LOG "[poweroff_charge] "

#define OFF_CHARGE_SOC_DEF	10	/* low battery soc threshold, percent */
#define OFF_CHARGE_VOLT_DEF	3500000	/* low battery voltage threshold, uV */
#define OFF_CHARGE_FULL_DEF	95	/* full soc threshold, percent */
#define OFF_CHARGE_POLL_MS	500	/* status poll interval, ms */

#ifdef POWEROFF_CHARGE_CAP_SHOW

#define SOC_TEXT_SCALE		4	/* font scale factor */
#define SOC_TEXT_MAX_CHARS	4	/* "100%" */
#define SOC_FONT_WIDTH		8
#define SOC_FONT_HEIGHT		16
#define SOC_TEXT_VERT_OFFSET	0	/* offset from screen center, pixels */

/* 8x16 glyphs for '%' and '0'-'9' */
static const unsigned char soc_glyphs[11][SOC_FONT_HEIGHT] = {
	{0x00, 0x00, 0x00, 0x00, 0xc2, 0xc6, 0x0c, 0x18,
	 0x30, 0x60, 0xc6, 0x86, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x38, 0x6c, 0xc6, 0xc6, 0xd6, 0xd6,
	 0xc6, 0xc6, 0x6c, 0x38, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x18, 0x38, 0x78, 0x18, 0x18, 0x18,
	 0x18, 0x18, 0x18, 0x7e, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x7c, 0xc6, 0x06, 0x0c, 0x18, 0x30,
	 0x60, 0xc0, 0xc6, 0xfe, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x7c, 0xc6, 0x06, 0x06, 0x3c, 0x06,
	 0x06, 0x06, 0xc6, 0x7c, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x0c, 0x1c, 0x3c, 0x6c, 0xcc, 0xfe,
	 0x0c, 0x0c, 0x0c, 0x1e, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0xfe, 0xc0, 0xc0, 0xc0, 0xfc, 0x06,
	 0x06, 0x06, 0xc6, 0x7c, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x38, 0x60, 0xc0, 0xc0, 0xfc, 0xc6,
	 0xc6, 0xc6, 0xc6, 0x7c, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0xfe, 0xc6, 0x06, 0x06, 0x0c, 0x18,
	 0x30, 0x30, 0x30, 0x30, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x7c, 0xc6, 0xc6, 0xc6, 0x7c, 0xc6,
	 0xc6, 0xc6, 0xc6, 0x7c, 0x00, 0x00, 0x00, 0x00},
	{0x00, 0x00, 0x7c, 0xc6, 0xc6, 0xc6, 0x7e, 0x06,
	 0x06, 0x06, 0x0c, 0x78, 0x00, 0x00, 0x00, 0x00},
};

static const unsigned char *soc_glyph(char c)
{
	if (c >= '0' && c <= '9')
		return soc_glyphs[c - '0' + 1];

	return soc_glyphs[0];
}

static u8 *soc_fb;
static int soc_fb_bpp;
static int soc_fb_line;
static int soc_fb_width;
static int soc_fb_height;
static u8 *soc_bg;
static int soc_bg_x;
static int soc_bg_y;
static int soc_bg_w;
static int soc_bg_h;
static int soc_bg_valid;
static int soc_last = -1;

static int off_charge_fb_info(void)
{
	int bpp = env_get_ulong("display_bpp", 10, 16) / 8;

	soc_fb = (u8 *)env_get_ulong("fb_addr", 16, 0);
	if (!soc_fb)
		return -1;
	if (bpp != 2 && bpp != 3 && bpp != 4)
		return -1;

	soc_fb_width = env_get_ulong("fb_width", 10, 0);
	soc_fb_height = env_get_ulong("fb_height", 10, 0);
	if (!soc_fb_width || !soc_fb_height)
		return -1;

	soc_fb_bpp = bpp;
	soc_fb_line = osd_canvas_align(soc_fb_width * bpp);
	if (!soc_fb_line)
		return -1;

	return 0;
}

static void off_charge_soc_reset(void)
{
	free(soc_bg);
	soc_bg = NULL;
	soc_bg_valid = 0;
	soc_last = -1;
}

static void off_charge_soc_capture(void)
{
	int tw = SOC_TEXT_MAX_CHARS * SOC_FONT_WIDTH * SOC_TEXT_SCALE;
	int th = SOC_FONT_HEIGHT * SOC_TEXT_SCALE;
	int width, height, x, y, row;

	if (soc_bg_valid)
		return;
	if (off_charge_fb_info())
		return;

	width = soc_fb_width;
	height = soc_fb_height;
	if (tw > width)
		tw = width;
	if (th > height)
		th = height;

	x = (width - tw) / 2;
	y = (height - th) / 2 + SOC_TEXT_VERT_OFFSET;
	if (x < 0)
		x = 0;
	if (y < 0)
		y = 0;

	soc_bg = malloc(tw * th * soc_fb_bpp);
	if (!soc_bg)
		return;

	for (row = 0; row < th; row++)
		memcpy(soc_bg + row * tw * soc_fb_bpp,
		       soc_fb + (y + row) * soc_fb_line + x * soc_fb_bpp,
		       tw * soc_fb_bpp);

	soc_bg_x = x;
	soc_bg_y = y;
	soc_bg_w = tw;
	soc_bg_h = th;
	soc_bg_valid = 1;
}

static void off_charge_soc_restore(void)
{
	int row;

	for (row = 0; row < soc_bg_h; row++)
		memcpy(soc_fb + (soc_bg_y + row) * soc_fb_line +
		       soc_bg_x * soc_fb_bpp,
		       soc_bg + row * soc_bg_w * soc_fb_bpp,
		       soc_bg_w * soc_fb_bpp);
}

static void off_charge_fb_block(int x, int y, u32 color)
{
	u8 *p;
	int i, j, k;

	for (i = 0; i < SOC_TEXT_SCALE; i++) {
		p = soc_fb + (y + i) * soc_fb_line + x * soc_fb_bpp;
		for (j = 0; j < SOC_TEXT_SCALE; j++) {
			for (k = 0; k < soc_fb_bpp; k++)
				*p++ = (color >> (8 * k)) & 0xff;
		}
	}
}

static void off_charge_soc_overlay(int soc)
{
	const unsigned char *glyph;
	u32 color;
	char text[8];
	int len, tw, x, y;
	int i, row, col;

	if (soc < 0)
		soc = 0;
	if (soc > 100)
		soc = 100;
	if (soc == soc_last)
		return;

	off_charge_soc_capture();
	if (!soc_bg_valid)
		return;

	off_charge_soc_restore();

	snprintf(text, sizeof(text), "%d%%", soc);
	len = strlen(text);
	if (len > SOC_TEXT_MAX_CHARS)
		len = SOC_TEXT_MAX_CHARS;
	tw = len * SOC_FONT_WIDTH * SOC_TEXT_SCALE;
	x = soc_bg_x + (soc_bg_w - tw) / 2;
	y = soc_bg_y;
	color = soc_fb_bpp == 4 ? 0xffffffff : 0xffffff;

	for (i = 0; i < len; i++) {
		glyph = soc_glyph(text[i]);
		for (row = 0; row < SOC_FONT_HEIGHT; row++) {
			for (col = 0; col < SOC_FONT_WIDTH; col++) {
				if (glyph[row] & (0x80 >> col))
					off_charge_fb_block(x + (i * SOC_FONT_WIDTH +
							 col) * SOC_TEXT_SCALE,
							    y + row * SOC_TEXT_SCALE,
							    color);
			}
		}
	}

	flush_cache((unsigned long)soc_fb,
		    (unsigned long)soc_fb_height * soc_fb_line);

	soc_last = soc;
	printf(POWEROFF_CHARGE_LOG "battery soc:%d%%\n", soc);
}
#endif //POWEROFF_CHARGE_CAP_SHOW

static void off_charge_led_red_blink(void)
{
	static int i;

	if (i++ % 2) {
		gpio_direction_output(led_r, 1);
		gpio_direction_output(led_g, 0);
		gpio_direction_output(led_b, 0);
	} else {
		gpio_direction_output(led_r, 0);
		gpio_direction_output(led_g, 0);
		gpio_direction_output(led_b, 0);
	}
}

static void off_charge_led_green_full(void)
{
	gpio_direction_output(led_r, 0);
	gpio_direction_output(led_g, 1);
	gpio_direction_output(led_b, 0);
}

static void off_charge_led_gpio_init(void)
{
	int ret;

	if (gpio_lookup_name(GPIO_LED_R, NULL, NULL, &led_r) ||
	    gpio_lookup_name(GPIO_LED_G, NULL, NULL, &led_g) ||
	    gpio_lookup_name(GPIO_LED_B, NULL, NULL, &led_b)) {
		printf("GPIO: led gpios not found\n");
		return;
	}

	ret = gpio_request(led_r, "low_battery_led_r");
	if (ret && ret != -EBUSY)
		printf("gpio: requesting pin %u failed\n", led_r);

	ret = gpio_request(led_g, "low_battery_led_g");
	if (ret && ret != -EBUSY)
		printf("gpio: requesting pin %u failed\n", led_g);

	ret = gpio_request(led_b, "low_battery_led_b");
	if (ret && ret != -EBUSY)
		printf("gpio: requesting pin %u failed\n", led_b);

	//default off led
	gpio_direction_output(led_r, 0);
	gpio_direction_output(led_g, 0);
	gpio_direction_output(led_b, 0);
}

static int off_charge_enabled(void)
{
	return env_get_ulong("off_charge_en", 10, 1);
}

static void off_charge_show_logo(void)
{
#ifdef POWEROFF_CHARGE_CAP_SHOW
	off_charge_soc_reset();
#endif //POWEROFF_CHARGE_CAP_SHOW
	/* show lowpower pic from logo partition, keep bootup logo on fail */
	if (run_command("imgread pic logo lowpower $loadaddr", 0)) {
		printf(POWEROFF_CHARGE_LOG "no lowpower pic, keep bootup logo\n");
		return;
	}
	run_command("bmp display $lowpower_offset", 0);
}

static int off_charge_low_battery(void)
{
	struct gauge_info info;
	int soc_th = env_get_ulong("low_battery_soc", 10, OFF_CHARGE_SOC_DEF);
	int volt_th = env_get_ulong("low_battery_volt", 10, OFF_CHARGE_VOLT_DEF);

	if (gauge_get_info(&info)) {
		/* gauge not ready, check voltage by charger ic */
		struct charger_status cs;

		if (charger_get_status(&cs))
			return 0;
		printf(POWEROFF_CHARGE_LOG "gauge fail, volt:%duV, threshold:%duV\n",
		       cs.vbat_uv, volt_th);
		return cs.vbat_uv < volt_th;
	}

	printf(POWEROFF_CHARGE_LOG "soc:%d%%(th %d%%), volt:%duV(th %duV)\n",
	       info.soc, soc_th, info.voltage_uv, volt_th);

	if (info.soc < soc_th)
		return 1;
	if (info.voltage_uv < volt_th)
		return 1;

	return 0;
}

static void off_charge_loop(void)
{
	struct charger_status cs;
	struct gauge_info info;
	int full_th = env_get_ulong("off_charge_full", 10, OFF_CHARGE_FULL_DEF);
	int exit_key = env_get_ulong("off_charge_exit_key", 10, 1);

	printf(POWEROFF_CHARGE_LOG "off mode charging, unplug or full(%d%%) to power off\n",
	       full_th);

	while (1) {
		mdelay(OFF_CHARGE_POLL_MS);
		off_charge_led_red_blink();

		if (charger_get_status(&cs)) {
			printf(POWEROFF_CHARGE_LOG "charger read fail, power off\n");
			pm_poweroff();
		}

		if (!cs.plugged) {
			printf(POWEROFF_CHARGE_LOG "usb unplugged, power off\n");
			pm_poweroff();
		}

		if (!gauge_get_info(&info)) {
#ifdef POWEROFF_CHARGE_CAP_SHOW
			off_charge_soc_overlay(info.soc);
#endif //POWEROFF_CHARGE_CAP_SHOW
			if (info.soc >= full_th ||
			    cs.psy_stat == POWER_SUPPLY_STATUS_FULL) {
				off_charge_led_green_full();
				printf(POWEROFF_CHARGE_LOG "charge full, power off\n");
				pm_poweroff();
			}
		}

		/* any console key exits to normal boot */
		if (exit_key && tstc()) {
			getchar();
			printf(POWEROFF_CHARGE_LOG "key pressed, continue boot\n");
#ifdef POWEROFF_CHARGE_CAP_SHOW
			off_charge_soc_reset();
#endif
			return;
		}
	}
}

static int do_poweroff_charge(cmd_tbl_t *cmdtp, int flag, int argc,
			      char * const argv[])
{
	const char *action = argc > 1 ? argv[1] : "check";
	char *mode;
	int plugged = 0;

	if (!strcmp(action, "force")) {
		off_charge_led_gpio_init();
		off_charge_show_logo();
		off_charge_loop();
		return CMD_RET_SUCCESS;
	}

	if (!off_charge_enabled())
		return CMD_RET_SUCCESS;

	off_charge_led_gpio_init();

	/* only trigger at cold boot */
	mode = env_get("reboot_mode");
	if (!mode) {
		run_command("get_rebootmode", 0);
		mode = env_get("reboot_mode");
	}
	if (!mode || strcmp(mode, "cold_boot")) {
		printf(POWEROFF_CHARGE_LOG "reboot_mode:%s, skip off charge check\n",
		       mode ? mode : "unknown");
		return CMD_RET_SUCCESS;
	}

	if (charger_get_plug_status(&plugged) || !plugged) {
		printf(POWEROFF_CHARGE_LOG "usb unplugged, normal boot\n");
		return CMD_RET_SUCCESS;
	}

	if (!off_charge_low_battery()) {
		printf(POWEROFF_CHARGE_LOG "battery ok, normal boot\n");
		return CMD_RET_SUCCESS;
	}

	printf(POWEROFF_CHARGE_LOG "battery low and usb plugged, enter off charge\n");
	off_charge_show_logo();
	off_charge_loop();

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(poweroff_charge, 2, 0, do_poweroff_charge,
	   "low battery off mode charging",
	   "poweroff_charge check - battery low at cold boot keeps charging\n"
	   "poweroff_charge force - enter off charge loop directly for debug\n"
);
