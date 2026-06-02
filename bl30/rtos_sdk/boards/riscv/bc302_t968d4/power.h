/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __POWER_H__
#define __POWER_H__

#include "common.h"

void str_hw_init(void);

void str_hw_disable(void);

u32 str_power_on(int shutdown_flag);

u32 str_power_off(int shutdown_flag);

void check_poweroff_status(void);

#endif

