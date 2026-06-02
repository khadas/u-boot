/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef SOC_BUSINESS_H
#define SOC_BUSINESS_H

#include "soc.h"

void soc_business_process(void);
void check_poweroff_status(void);

extern uint32_t _lowpower_ram_load_start[];
extern uint32_t _lowpower_ram_start[];
extern uint32_t _lowpower_ram_end[];

#if (configUSE_TICKLESS_IDLE == 1)
/* time duration
 * ------ with 32K clk switch ------
 * 1. time during mtime_stop before wfi:
 *  24M timer_duration ≈ 38 us
 * 2. time during configPRE_SLEEP_PROCESSING:
 *  24M timer_duration ≈ 336 us
 * 3. time during configPOST_SLEEP_PROCESSING:
 *  24M timer_duration ≈ 2470.5 us
 * 4. time during mtime_stop after wfi:
 *  24M timer_duration ≈ 2470.5 + 18.5 = 2489 us
 *
 * ------ with 32K clk switch ------
 * 1. time during mtime_stop before wfi:
 *  24M timer_duration ≈ 38 us
 * 2. time during mtime_stop after wfi:
 *  24M timer_duration ≈ 19 us
 */
#define AO_TIMER_COMPENSATION_STR_B_WFI (38 * 12)
#define AO_TIMER_COMPENSATION_STR_A_WFI (19 * 12)
#define AO_TIMER_COMPENSATION_STR_B_WFI_32K (38 * 12)
#define AO_TIMER_COMPENSATION_STR_A_WFI_32K (2489 * 12)

#define AO_TIMER_DIV_TIMEBASE_MTIME (AO_TIMER_SRC / configCPU_CLOCK_HZ * 2 - 1)
#define AO_TICKLESS_TIMER_SRC_NORMAL AO_TIMER_SRC
#define AO_TICKLESS_TIMER_FREQ_NORMAL configCPU_CLOCK_HZ
#define AO_TIMER_COUNT_ONE_TICK_NORMAL (AO_TICKLESS_TIMER_FREQ_NORMAL / configTICK_RATE_HZ)

#ifdef CONFIG_AO_TICKLESS_TIMER_FREQ_SWITCH
#define AO_TICKLESS_TIMER_SRC_STR 32768
#define AO_TICKLESS_TIMER_FREQ_STR (AO_TICKLESS_TIMER_SRC_STR / (AO_TIMER_DIV_DEFAULT + 1) * 2)
#define AO_TIMER_COUNT_ONE_TICK_STR (AO_TICKLESS_TIMER_FREQ_STR / configTICK_RATE_HZ)
#define AO_TIMER_COUNT_ONE_TICK_RATIO (AO_TIMER_COUNT_ONE_TICK_NORMAL / AO_TIMER_COUNT_ONE_TICK_STR)

uint32_t xGetTicklessTimerNewFreq(void);
inline void vPreSleepProcessing(uint32_t *xModifiableIdleTime);
inline void vPostSleepProcessing(uint32_t xExpectedIdleTime);
#endif

#endif

#endif

