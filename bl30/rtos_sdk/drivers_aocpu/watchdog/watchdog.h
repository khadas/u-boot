/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __AMLOGIC_WATCHDOG_H_
#define __AMLOGIC_WATCHDOG_H_

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void vWatchdogEnable(void);
void vWatchdogDisable(void);
void vWatchdogReboot(void);
void vWatchdogUpdate(bool oscin32k);

#ifdef __cplusplus
}
#endif

#endif /* __AMLOGIC_WATCHDOG_H_ */
