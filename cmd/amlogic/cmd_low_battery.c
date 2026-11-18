// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2026 Amlogic, Inc. All rights reserved.
 *
 * low_battery: low battery check at boot.
 *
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

#define LOW_BATTERY_LOG "[low_battery] "

#define LOW_BATTERY_SOC_DEF	3	/* low battery soc threshold, percent */
//USB DCP (2A/2.4A), USB CDP (1.5A), NSA(Non-standard adaptor(1A/2A/2.1A/2.4A)), SDP(0.5A)
#define LOW_BATTERY_VOLT_DEF	3500000	/* low battery voltage threshold, uV */
#define LOW_BAT_VOLT_DEF_SDP	3400000	/* low battery voltage threshold with usb sdp, uV */
#define LOW_BAT_VOLT_DEF_NSA	3300000	/* low battery voltage threshold with usb NSA, uV */
#define LOW_BAT_VOLT_DEF_CDP	3200000	/* low battery voltage threshold with usb cdp, uV */
#define LOW_BAT_VOLT_DEF_DCP	3100000	/* low battery voltage threshold with usb dcp, uV */
#define LOW_BATTERY_POLL_MS	500	/* status poll interval, ms */
#define LOW_BATTERY_LED_BLINK_MS	5000	/* led blink time, ms */

static void low_battery_led_red_bling(int i)
{
	if (i % 2) {
		int remain = (LOW_BATTERY_LED_BLINK_MS / LOW_BATTERY_POLL_MS - i + 1) / 2;

		if (remain >= 0)
			printf(LOW_BATTERY_LOG "time left: %d s to poweroff...\n", remain);

		gpio_direction_output(led_r, 1);
		gpio_direction_output(led_g, 0);
		gpio_direction_output(led_b, 0);
	} else {
		gpio_direction_output(led_r, 0);
		gpio_direction_output(led_g, 0);
		gpio_direction_output(led_b, 0);
	}
}

static void low_battery_led_gpio_init(void)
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

static int low_battery_enabled(void)
{
	return env_get_ulong("low_battery_en", 10, 1);
}

static void low_battery_show_logo(void)
{
	/* show bootup_lowcurrent pic from logo partition, keep bootup logo on fail */
	if (run_command("imgread pic logo bootup_lowcurrent $loadaddr", 0)) {
		printf(LOW_BATTERY_LOG "no bootup_lowcurrent pic, keep bootup logo\n");
		return;
	}
	run_command("bmp display $bootup_lowcurrent_offset", 0);
}

static int low_battery_check(void)
{
	struct gauge_info info;
	struct charger_status cs;
	int soc_th = env_get_ulong("low_battery_soc", 10, LOW_BATTERY_SOC_DEF);
	int volt_th = env_get_ulong("low_battery_volt", 10, LOW_BATTERY_VOLT_DEF);
	int volt_th_sdp = env_get_ulong("low_bat_volt_sdp", 10, LOW_BAT_VOLT_DEF_SDP);
	int volt_th_nsa = env_get_ulong("low_bat_volt_nsa", 10, LOW_BAT_VOLT_DEF_NSA);
	int volt_th_cdp = env_get_ulong("low_bat_volt_cdp", 10, LOW_BAT_VOLT_DEF_CDP);
	int volt_th_dcp = env_get_ulong("low_bat_volt_dcp", 10, LOW_BAT_VOLT_DEF_DCP);

	if (gauge_get_info(&info)) {
		printf(LOW_BATTERY_LOG "only vbus, normal boot\n");
		return 0;
	}
	if (charger_get_status(&cs)) {
		printf(LOW_BATTERY_LOG "charger read fail.\n");
		return 1;
	}

	printf(LOW_BATTERY_LOG "soc:%d%%(th%d%%),volt:%dmV(th%dmV),ibat:%ldmA(%d %d %d %dmV)%d\n",
	       info.soc, soc_th, info.voltage_uv / 1000, volt_th / 1000, info.current_ua / 1000,
	       volt_th_sdp / 1000, volt_th_nsa / 1000, volt_th_cdp / 1000, volt_th_dcp / 1000,
	       cs.vbus_type);

	if (info.current_ua < 0) { //Discharging
		if (info.voltage_uv < volt_th)
			return 1;
		if (info.soc < soc_th)
			return 1;
	} else { //Charging(usb plug in)
		if (cs.vbus_type == POWER_SUPPLY_SGM41542S_OTG_MODE ||
		    cs.vbus_type == POWER_SUPPLY_SGM41542S_NOT_INPUT) {
			if (info.voltage_uv < volt_th)
				return 1;
		} else if (cs.vbus_type == POWER_SUPPLY_SGM41542S_USB_DCP) {
			if (info.voltage_uv < volt_th_dcp)
				return 1;
		} else if (cs.vbus_type == POWER_SUPPLY_SGM41542S_USB_CDP) {
			if (info.voltage_uv < volt_th_cdp)
				return 1;
		} else if (cs.vbus_type == POWER_SUPPLY_SGM41542S_NON_STANDARD) {
			if (info.voltage_uv < volt_th_nsa)
				return 1;
		} else { //SDP, other UNKNOWN
			if (info.voltage_uv < volt_th_sdp)
				return 1;
		}
	}

	printf(LOW_BATTERY_LOG "battery ok, normal boot\n");
	return 0;
}

static void low_battery_loop(void)
{
	int i = 0;
	int exit_key = env_get_ulong("off_charge_exit_key", 10, 1);

	while (1) {
		mdelay(LOW_BATTERY_POLL_MS);
		low_battery_led_red_bling(i);

		if (i++ > LOW_BATTERY_LED_BLINK_MS / LOW_BATTERY_POLL_MS) {
			printf(LOW_BATTERY_LOG "power off, need charge\n");
			pm_poweroff();
		}

		/* any console key exits to normal boot */
		if (exit_key && tstc()) {
			getchar();
			printf(LOW_BATTERY_LOG "key pressed, continue boot\n");
			return;
		}
	}
}

static int do_low_battery(cmd_tbl_t *cmdtp, int flag, int argc,
			  char * const argv[])
{
	const char *action = argc > 1 ? argv[1] : "check";

	if (!strcmp(action, "force")) {
		low_battery_led_gpio_init();
		low_battery_show_logo();
		low_battery_loop();
		return CMD_RET_SUCCESS;
	}

	if (!low_battery_enabled())
		return CMD_RET_SUCCESS;

	low_battery_led_gpio_init();

	if (!low_battery_check())
		return CMD_RET_SUCCESS;

	printf(LOW_BATTERY_LOG "battery is low, please plug usb charge!!!\n");
	low_battery_show_logo();
	low_battery_loop();

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(low_battery, 2, 0, do_low_battery,
	   "low battery off need charging",
	   "low_battery check - battery low at boot keeps charging\n"
	   "low_battery force - enter off charge loop directly for debug\n"
);
