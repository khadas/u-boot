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

#if (configUSE_TICKLESS_IDLE == 1)
/* time duration
 * ------ with 32K clk switch ------
 * 1. time during tick timer stop before wfi:
 *  sys_clk 24M, tick_timer_clk 1M, timer_duration ≈ 57.316 us
 * 2. time during tick timer stop after wfi:
 *  sys_clk 24M, tick_timer_clk 1M, timer_duration ≈ 37.059 us
 */
#define AO_TIMER_COMPENSATION_STR_B_WFI (57)
#define AO_TIMER_COMPENSATION_STR_A_WFI (37)
#define AO_TIMER_COMPENSATION_STR_A_WFI_32K AO_TIMER_COMPENSATION_STR_A_WFI

#define AO_TICKLESS_TIMER_FREQ_NORMAL configCPU_CLOCK_HZ
#define AO_TIMER_COUNT_ONE_TICK_NORMAL (AO_TICKLESS_TIMER_FREQ_NORMAL / configTICK_RATE_HZ)

#ifdef CONFIG_AO_TICKLESS_TIMER_FREQ_SWITCH
#define AO_TICKLESS_TIMER_SRC_STR 32768
#define AO_TICKLESS_TIMER_FREQ_STR AO_TICKLESS_TIMER_SRC_STR
#define AO_TIMER_COUNT_ONE_TICK_STR (AO_TICKLESS_TIMER_FREQ_STR / configTICK_RATE_HZ)
#define AO_TIMER_COUNT_ONE_TICK_RATIO (AO_TIMER_COUNT_ONE_TICK_NORMAL / AO_TIMER_COUNT_ONE_TICK_STR)

uint32_t xGetTicklessTimerNewFreq(void);
inline void vPreSleepProcessing(uint32_t *xModifiableIdleTime);
inline void vPostSleepProcessing(uint32_t xExpectedIdleTime);
#endif

#endif

#endif

