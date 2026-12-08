/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __POWER_H__
#define __POWER_H__

void str_hw_init(void);

void str_hw_disable(void);

u32 str_power_on(int shutdown_flag);

u32 str_power_off(int shutdown_flag);

/*
 * Arm/disarm the PMIC power key (IP6232 INT) STR wakeup source.
 * The power key is wired to the PMIC, not to a SoC GPIO.
 */
void vPwrKeyWakeInit(void);

void vPwrKeyWakeDeinit(void);

#endif
