// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2026 Amlogic, Inc & SGMICRO Incorporated.
 *
 * charger cmd: show sgm41542s charger ic status, usb plug status
 * and ship mode control
 */

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <command.h>
#include <amlogic/aml_charger.h>

static const char *const vbus_type_str[] = {
	"NOT_INPUT",
	"SDP",
	"CDP",
	"DCP",
	"reserved",
	"UNKNOWN",
	"NON_STANDARD",
	"OTG"
};

static const char *const chrg_stat_str[] = {
	"Charge_Disable",
	"Pre_Charge",
	"Fast_Charging",
	"Charging_Terminated",
};

static const char *const psy_stat_str[] = {
	"Unknown",
	"Charging",
	"Discharging",
	"Not_Battery",
	"Full",
};

static int do_charger_ship_mode(int argc, char * const argv[])
{
	int ret;
	int enabled = 0;

	if (argc >= 3) {
		if (!strcmp(argv[2], "on")) {
			ret = charger_set_ship_mode(1);
		} else if (!strcmp(argv[2], "off")) {
			ret = charger_set_ship_mode(0);
		} else {
			printf("illegal ship mode value: %s, use on/off\n",
			       argv[2]);
			return CMD_RET_FAILURE;
		}
		if (ret) {
			printf("set ship mode fail, ret:%d\n", ret);
			return CMD_RET_FAILURE;
		}
		return CMD_RET_SUCCESS;
	}

	ret = charger_get_ship_mode(&enabled);
	if (ret) {
		printf("get ship mode fail, ret:%d\n", ret);
		return CMD_RET_FAILURE;
	}
	printf("ship mode    : %d\n", enabled);

	return CMD_RET_SUCCESS;
}

static int do_charger(cmd_tbl_t *cmdtp, int flag, int argc, char * const argv[])
{
	struct charger_status status;
	int ret;
	int plugged, gpio;

	if (argc == 2 && !strcmp(argv[1], "plug")) {
		ret = charger_get_plug_status(&plugged);
		if (ret) {
			printf("get usb plug status fail, ret:%d\n", ret);
			return CMD_RET_FAILURE;
		}
		printf("usb plug status: %s\n", plugged ? "plugged" : "unplugged");
		/* return plug state for script usage */
		return plugged ? CMD_RET_SUCCESS : CMD_RET_FAILURE;
	}

	if (argc == 2 && !strcmp(argv[1], "gpio")) {
		/* BAT_CHR_STAT gpio(GPIOD_16): level 0 charging, 1 not charging */
		ret = charger_get_stat_gpio(&gpio);
		if (ret) {
			printf("get bat_chr_stat fail, ret:%d\n", ret);
			return CMD_RET_FAILURE;
		}
		printf("bat_chr_stat gpio level: %d (%s)\n",
		       gpio, gpio ? "not charging" : "charging");
		/* return success when charging for script usage */
		return gpio ? CMD_RET_FAILURE : CMD_RET_SUCCESS;
	}

	if (argc >= 2 && !strcmp(argv[1], "ship"))
		return do_charger_ship_mode(argc, argv);

	if (argc == 2 && !strcmp(argv[1], "en")) {
		ret = charger_set_charge_en(1);
		if (ret) {
			printf("set charge en fail, ret:%d\n", ret);
			return CMD_RET_FAILURE;
		}
		return CMD_RET_SUCCESS;
	}
	if (argc == 2 && !strcmp(argv[1], "dis")) {
		ret = charger_set_charge_en(0);
		if (ret) {
			printf("set charge en fail, ret:%d\n", ret);
			return CMD_RET_FAILURE;
		}
		return CMD_RET_SUCCESS;
	}

	ret = charger_get_status(&status);
	if (ret) {
		printf("get charger status fail, ret:%d\n", ret);
		return CMD_RET_FAILURE;
	}

	printf("usb plug     : %s\n", status.plugged ? "plugged" : "unplugged");
	printf("vbus type    : %s\n", vbus_type_str[status.vbus_type]);
	printf("vbus pwr good: %d\n", status.pg_stat);
	printf("charge gpio  : %s\n", status.gpio ? "up" : "down");
	printf("charge status: %s\n", chrg_stat_str[status.chg_stat]);
	printf("power supply : %s\n", psy_stat_str[status.psy_stat]);
	printf("fault data   : 0x%02x\n", status.fault);
	printf("vbus volt    : %dmV\n", status.vbus_uv / 1000);
	printf("vsys volt    : %dmV\n", status.vsys_uv / 1000);
	printf("vbat volt    : %dmV\n", status.vbat_uv / 1000);
	printf("ibus curr    : %d.%dmA\n", status.ibus_ua / 1000, status.ibus_ua % 1000);
	printf("ibat curr    : %d.%dmA\n", status.ibat_ua / 1000, status.ibat_ua % 1000);
	printf("ship mode    : %s\n", status.ship ? "on" : "off");
	printf("charging en  : %s\n", status.chg_en ? "en" : "dis");

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(charger, 3, 0, do_charger,
	   "sgm41542s charger cmds",
	   "charger - show charger ic status\n"
	   "charger plug - show usb plug status, return 1 plugged 0 unplugged\n"
	   "charger gpio - show bat_chr_stat(GPIOD_16) level, return 0 charging 1 not\n"
	   "charger ship - show ship mode flag\n"
	   "charger ship on - enter ship mode, batfet off, system power off\n"
	   "charger ship off - clear ship mode flag\n"
	   "charger en - enable charge\n"
	   "charger dis - disable charge\n"
);
