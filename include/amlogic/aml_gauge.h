/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2026 Amlogic, Inc & Cellwise Incorporated.
 *
 * Amlogic u-boot battery gauge ic interface for cw221x
 */

#ifndef _AML_GAUGE_H_
#define _AML_GAUGE_H_

#include <linux/types.h>

struct gauge_info {
	int soc;		/* battery capacity, 0-100 */
	u32 voltage_uv;		/* battery voltage in uV */
	long current_ua;	/* battery current in uA, plus charge minus discharge */
	int temp_degc_x10;	/* battery temperature, 0.1 degrees C unit */
	int cycle;		/* battery cycle count */
	int soh;		/* state of health, 0-100 */
};

/* init battery gauge ic at board_init, update profile if needed */
int gauge_power_init(void);

/* refresh and get full battery info from gauge ic */
int gauge_get_info(struct gauge_info *info);

/* get cached battery capacity, 0-100 */
int gauge_get_capacity(int *soc);

/* get cached battery voltage in uV */
int gauge_get_voltage(int *uv);

/*
 * refresh and get battery temperature from gauge ic, 0.1 degrees C unit.
 * reports -400 (-40.0C) when no battery is attached.
 */
int gauge_get_temperature(int *temp_degc_x10);

#endif /* __AML_GAUGE_H__ */
