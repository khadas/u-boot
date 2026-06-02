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
#ifdef CONFIG_AOCPU_PSO
#include "n200_pso.h"
#endif
#include "suspend.h"
#include "soc_business.h"
#include "ao_domain_ress.h"

static void config_eclic_irqs(void)
{
	eclic_init(ECLIC_NUM_INTERRUPTS);
	eclic_set_nlbits(0);
}

void soc_business_process(void)
{
	aoclk_to_sysclk();
#if (defined(AOCPU_TIMER_DIV) && defined(CONFIG_TIMEBASE_MTIME))
	config_ao_timer_freq(AO_TIMER_SRC, 1000000);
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
	if (ao_domain_in_lpm_mode() && !pso_skip_32k())
		return AO_TICKLESS_TIMER_FREQ_STR;
	else
		return AO_TICKLESS_TIMER_FREQ_NORMAL;
}

inline void vPreSleepProcessing(uint32_t *xModifiableIdleTime)
{
	(void)xModifiableIdleTime;
	if (!ao_domain_in_lpm_mode())
		return;

	*xModifiableIdleTime = 0;

	/* fsm off */
	pso_power_off();
}

inline void vPostSleepProcessing(uint32_t xExpectedIdleTime)
{
	(void)xExpectedIdleTime;
	if (!ao_domain_in_lpm_mode())
		return;
}
#endif
