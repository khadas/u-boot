// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2026 Amlogic, Inc. All rights reserved.
 *
 * off_charge_android: enter android off mode charging in u-boot
 *
 * At cold boot, if the pmic woke up from a usb insert and the charger
 * reports usb plugged, set androidboot.mode=charger so android boots
 * into its charging ui.
 */

#include <stdio.h>
#include <string.h>
#include <command.h>
#include <env.h>
#include <amlogic/aml_charger.h>
#include <amlogic/aml_pmic.h>

#define OFF_CHARGE_ANDROID_LOG "[off_charge_android] "

static int off_charge_android_enabled(void)
{
	return env_get_ulong("off_charge_android_en", 10, 1);
}

static int off_charge_android_usb_boot(void)
{
	int usb_boot = 0;
	int plugged = 0;
	int ret;

	ret = ip6232_get_usb_boot(&usb_boot);
	if (ret) {
		printf(OFF_CHARGE_ANDROID_LOG "read pmic usb boot flag fail %d\n",
		       ret);
		return 0;
	}
	if (!usb_boot) {
		printf(OFF_CHARGE_ANDROID_LOG "pmic usb insert boot not set\n");
		return 0;
	}

	if (charger_get_plug_status(&plugged) || !plugged) {
		printf(OFF_CHARGE_ANDROID_LOG "pmic usb boot but usb unplugged\n");
		return 0;
	}

	printf(OFF_CHARGE_ANDROID_LOG "usb plugged pmic wake, boot android charger mode\n");
	run_command("setenv bootconfig ${bootconfig} androidboot.mode=charger", 0);

	return 1;
}

static int do_off_charge_android(cmd_tbl_t *cmdtp, int flag, int argc,
				 char * const argv[])
{
	const char *action = argc > 1 ? argv[1] : "check";
	char *mode;

	if (!strcmp(action, "force")) {
		off_charge_android_usb_boot();
		return CMD_RET_SUCCESS;
	}

	if (!off_charge_android_enabled())
		return CMD_RET_SUCCESS;

	/* only trigger at cold boot */
	mode = env_get("reboot_mode");
	if (!mode) {
		run_command("get_rebootmode", 0);
		mode = env_get("reboot_mode");
	}
	if (!mode || strcmp(mode, "cold_boot")) {
		printf(OFF_CHARGE_ANDROID_LOG "reboot_mode:%s, skip off charge check\n",
		       mode ? mode : "unknown");
		return CMD_RET_SUCCESS;
	}

	off_charge_android_usb_boot();

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(off_charge_android, 2, 0, do_off_charge_android,
	   "android off mode charging",
	   "off_charge_android check - boot android charger mode if pmic usb boot\n"
	   "off_charge_android force - check regardless of enable and reboot mode\n"
);
