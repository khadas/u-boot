/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "common.h"
#include "soc.h"
#include "n200_eclic.h"
#include "n200_func.h"
#include "riscv_encoding.h"
#include "timer_source.h"
#include "stick_mem.h"
#include "soc_business.h"
#include "suspend.h"
#include "ao_domain_ress.h"

static void config_eclic_irqs(void)
{
	eclic_init(ECLIC_NUM_INTERRUPTS);
	eclic_set_nlbits(0);
}

void soc_business_process(void)
{
#if (defined(AOCPU_TIMER_DIV) && defined(CONFIG_TIMEBASE_MTIME))
	config_ao_timer_freq(AO_TIMER_SRC, configCPU_CLOCK_HZ);
#endif
	config_eclic_irqs();
#ifdef CONFIG_AOCPU_BUSRESPERR_DETECTION
	config_eclic_busresperr_irq();
#endif
	config_pmp();
	stick_mem_init();
	stick_mem_write(STICK_REBOOT_FLAG, WATCHDOG_REBOOT);
}

#define PWR_STATE_WAIT_ON 16
void check_poweroff_status(void)
{
	const TickType_t xTimeout = pdMS_TO_TICKS(500); //Set timeout duration to 500ms
	TickType_t xStartTick;

	xStartTick = xTaskGetTickCount();

	/*Wait for cputop fsm switch to WAIT_ON*/
	while (((REG32(PWRCTRL_CPUTOP_FSM_STS0) >> 12) & 0x1F) != PWR_STATE_WAIT_ON) {
		if (xTaskGetTickCount() - xStartTick >= xTimeout) {
			printf("cputop fsm check timed out!\n");
			printf("PWRCTRL_CPUTOP_FSM_STS0: %x\n", REG32(PWRCTRL_CPUTOP_FSM_STS0));
			vTaskSuspend(NULL);
		}
	}
}

#if (configUSE_TICKLESS_IDLE == 1) && (defined CONFIG_AO_TICKLESS_TIMER_FREQ_SWITCH)
uint32_t xGetTicklessTimerNewFreq(void)
{
	/* need to use a flag to distinguish suspend or not */
	if (ao_domain_in_lpm_mode())
		return AO_TICKLESS_TIMER_FREQ_STR;
	else
		return AO_TICKLESS_TIMER_FREQ_NORMAL;
}

inline void vPreSleepProcessing(uint32_t *xModifiableIdleTime)
{
	(void)xModifiableIdleTime;
	/* need to use a flag to distinguish suspend or not */
	if (!ao_domain_in_lpm_mode())
		return;

#ifdef AOCPU_TIMER_DIV
	/* switch ao timer freq */
	REG32(AOCPU_TIMER_DIV) = AO_TIMER_DIV_DEFAULT;
#endif

	/* switch ao clk to 32K */
	aoclk_to_32k();
}

inline void vPostSleepProcessing(uint32_t xExpectedIdleTime)
{
	(void)xExpectedIdleTime;
	/* need to use a flag to distinguish suspend or not */
	if (!ao_domain_in_lpm_mode())
		return;

	pre_aoclk_to_24m();

#ifdef AOCPU_TIMER_DIV
	/* restore ao timer freq */
	REG32(AOCPU_TIMER_DIV) = AO_TIMER_DIV_TIMEBASE_MTIME;
#endif
	/* restore ao clk to 24M */
	aoclk_to_24m();
}
#endif
