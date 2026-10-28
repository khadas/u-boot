// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2026 Amlogic, Inc & Cellwise Incorporated.
 *
 * gauge cmd: show cw221x battery gauge ic info
 */

#include <stdio.h>
#include <errno.h>
#include <command.h>
#include <amlogic/aml_gauge.h>

static int do_gauge(cmd_tbl_t *cmdtp, int flag, int argc, char * const argv[])
{
	struct gauge_info info;
	int ret;

	ret = gauge_get_info(&info);
	if (ret) {
		printf("get gauge info fail, ret:%d\n", ret);
		return CMD_RET_FAILURE;
	}

	printf("battery soc    : %d%%\n", info.soc);
	printf("battery volt   : %dmV\n", info.voltage_uv / 1000);
	printf("battery current: %ld.%ldmA\n", info.current_ua / 1000, abs(info.current_ua % 1000));
	printf("battery temp   : %d.%d C\n", info.temp_degc_x10 / 10, info.temp_degc_x10 % 10);
	printf("battery cycle  : %d\n", info.cycle);
	printf("battery soh    : %d%%\n", info.soh);

	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(gauge, 1, 0, do_gauge,
	   "cw221x battery gauge cmds",
	   "gauge - show battery soc/voltage/current/temp/cycle/soh\n"
);
