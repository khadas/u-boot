/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __AMLOGIC_WATCHDOG_DATA_H_
#define __AMLOGIC_WATCHDOG_DATA_H_

#include <register.h>

#define REG_WATCHDOG_CTRL	WATCHDOG_CNTL
#define REG_WATCHDOG_CNT	WATCHDOG_TCNT
#define REG_WATCHDOG_CLR	WATCHDOG_RESET

#define BIT_WATCHDOG_RESET_EN	BIT(21)

#endif /* __AMLOGIC_WATCHDOG_DATA_H_ */
