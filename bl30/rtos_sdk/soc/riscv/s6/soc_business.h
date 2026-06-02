/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef SOC_BUSINESS_H
#define SOC_BUSINESS_H

#include "soc.h"

void create_mte_fix_task(void);
void delete_mte_fix_task(void);
void soc_business_process(void);
void check_poweroff_status(void);

#if (configUSE_TICKLESS_IDLE == 1)
/* time duration
 * 1. time during mtime_stop before wfi:
 * 166M timer_duration ≈ 5 ~ 6 us
 *  24M timer_duration ≈ 130 us
 * instret_num = 77
 * 2. time during wfi:
 * 166M timer_duration ≈ ulReloadValue + 1 us
 *  24M timer_duration ≈ ulReloadValue + 15 us
 * instret_num = 13
 * 3. time during mtime_stop after wfi:
 * 166M timer_duration ≈ 3 ~ 4 us
 *  24M timer_duration ≈ 69 us
 * instret_num = 47
 */
#define AO_TIMER_COMPENSATION_NORMAL_B_WFI (6 * 12)
#define AO_TIMER_COMPENSATION_NORMAL_A_WFI (4 * 12)
#define AO_TIMER_COMPENSATION_STR_B_WFI (130 * 12)
#define AO_TIMER_COMPENSATION_STR_A_WFI (69 * 12)

#define AO_TICKLESS_TIMER_SRC_NORMAL AO_TIMER_SRC
#define AO_TICKLESS_TIMER_FREQ_NORMAL (AO_TICKLESS_TIMER_SRC_NORMAL / (AO_TIMER_DIV_DEFAULT+1) * 2)
#define AO_TIMER_COUNT_ONE_TICK_NORMAL (AO_TICKLESS_TIMER_FREQ_NORMAL / configTICK_RATE_HZ)

#endif

#endif

