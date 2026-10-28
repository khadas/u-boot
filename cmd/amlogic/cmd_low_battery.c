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

#define LOW_BATTERY_SOC_DEF	5	/* low battery soc threshold, percent */
#define LOW_BATTERY_VOLT_DEF	3500000	/* low battery voltage threshold, uV */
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
	int soc_th = env_get_ulong("low_battery_soc", 10, LOW_BATTERY_SOC_DEF);
	int volt_th = env_get_ulong("low_battery_volt", 10, LOW_BATTERY_VOLT_DEF);

	if (gauge_get_info(&info)) {
		printf(LOW_BATTERY_LOG "only vbus, normal boot\n");
		return 0;
	}

	printf(LOW_BATTERY_LOG "soc:%d%%(th %d%%), volt:%duV(th %duV)\n",
	       info.soc, soc_th, info.voltage_uv, volt_th);

	if (info.voltage_uv < volt_th)
		return 1;

	if (info.soc < soc_th)
		return 1;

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
