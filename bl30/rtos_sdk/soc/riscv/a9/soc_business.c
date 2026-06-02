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
#include "n200_timer.h"
#include "riscv_encoding.h"
#include "timer_source.h"
#include "stick_mem.h"
#include "soc_business.h"
#include "suspend.h"
#include "ao_domain_ress.h"
#include <string.h>

#define IRQ_MAX		32
typedef struct {
	int64_t remain_time_cnt;
	volatile uint8_t *irq_pend[IRQ_MAX];
	int irq_pend_cnt;
} lpm_var_t;

static lpm_var_t *lpm_var;
static inline void copy_lowpower_ram_section(void)
{
	uint32_t *src = _lowpower_ram_load_start;
	uint32_t *dst = _lowpower_ram_start;
	uint32_t *end = _lowpower_ram_end;

	/* coverity[infinite_loop] */
	while (dst < end)
		*dst++ = *src++;

	lpm_var = pvPortMalloc(sizeof(lpm_var_t));
	if (lpm_var)
		memset(lpm_var, 0, sizeof(lpm_var_t));
	else
		/* coverity[infinite_loop] */
		configASSERT(lpm_var != NULL);
}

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

	copy_lowpower_ram_section();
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

/* Only check wakeup source interrupts under the 32K scenario. */
static inline void check_irq_enable(void)
{
	lpm_var->irq_pend_cnt = 0;
	for (int i = 0; i < IRQ_MAX; i++) {
		if (eclic_get_enable(i)) {
			lpm_var->irq_pend[lpm_var->irq_pend_cnt++] = (volatile uint8_t *)
				(ECLIC_ADDR_BASE + ECLIC_INT_IP_OFFSET + (uint32_t)i * 4);
		}
	}
}

#define MTIMECMP_L()		(*(uint32_t *)(TIMER_CTRL_ADDR + TIMER_MTIMECMP))
#define MTIMECMP_H()		(*(uint32_t *)(TIMER_CTRL_ADDR + TIMER_MTIMECMP + 4))
#define MTIME_H()		(*(volatile uint32_t *)(TIMER_CTRL_ADDR + TIMER_MTIME + 4))
#define MTIME_L()		(*(volatile uint32_t *)(TIMER_CTRL_ADDR + TIMER_MTIME))
#define GET_MTIER_VAL()		(((uint64_t)MTIME_H() << 32) | MTIME_L())
#define GET_MTIER_CMP_VAL()	(((uint64_t)MTIMECMP_H() << 32) | MTIMECMP_L())

static inline void mtime_set_counter(uint64_t cnt)
{
	MTIME_H() = (cnt >> 32) & 0xFFFFFFFF;
	MTIME_L() = cnt & 0xFFFFFFFF;
}

static inline uint64_t GET_CYCLE(void)
{
	while (1) {
		uint32_t hi = read_csr(mcycleh);
		uint32_t lo = read_csr(mcycle);

		if (hi == read_csr(mcycleh))
			return ((uint64_t)hi << 32) | lo;
	}
}

__section(".lowpower_ram") __noinline __used __attribute__((optimize("Os")))
static void loop(uint64_t dly)
{
	int idx = lpm_var->irq_pend_cnt;
	uint64_t cur;
	/* 5. switch ao clk to 32K */
	aoclk_to_32k();
	/* 6. Recode cycle count */
	uint64_t pre = GET_CYCLE() + (dly << 1);
	/* 7. main flow — read pre-computed pending registers */
	cur = GET_CYCLE();
	do {
		if (!idx)
			idx = lpm_var->irq_pend_cnt;
		if (*lpm_var->irq_pend[--idx])
			break;

		cur = GET_CYCLE();
	} while (pre >= cur);

	lpm_var->remain_time_cnt = pre - cur;
}

inline void vPreSleepProcessing(uint32_t *xModifiableIdleTime)
{
	/* need to use a flag to distinguish suspend or not */
	if (!ao_domain_in_lpm_mode())
		return;

#ifdef AOCPU_TIMER_DIV
	/* switch ao timer freq */
	REG32(AOCPU_TIMER_DIV) = AO_TIMER_DIV_DEFAULT;
#endif
	*xModifiableIdleTime = 0;
}

inline void vPostSleepProcessing(uint32_t xExpectedIdleTime)
{
	uint64_t cmp, now, dly;

	(void)xExpectedIdleTime;
	/* need to use a flag to distinguish suspend or not */
	if (!ao_domain_in_lpm_mode())
		return;

	/* 1. check irq enable status */
	check_irq_enable();
	/* 2. stop time and calc the delay time */
	mtime_stop();
	/* 3. check wakeup source */
	cmp = GET_MTIER_CMP_VAL();
	now = GET_MTIER_VAL();
	/* the timer may have already expired (mtime >= mtimecmp), in that case
	 * the unsigned subtraction would wrap to a huge loop bound
	 */
	dly = (cmp > now) ? (cmp - now) : 0;
	loop(dly);

	/*  switch clk to 24M */
	pre_aoclk_to_24m();

#ifdef AOCPU_TIMER_DIV
	/* restore ao timer freq */
	REG32(AOCPU_TIMER_DIV) = AO_TIMER_DIV_TIMEBASE_MTIME;
#endif
	/* restore ao clk to 24M */
	aoclk_to_24m();
	/* 1. check wakeup source */
	/* 2. if timer expires, pend the interrupt.*/
	/* 3. Other peripheral interrupts require time compensation. */
	/* Debug log */
	if (lpm_var->remain_time_cnt <= 0) {// timer expires, Pending timer irq
		mtime_set_counter(((uint64_t)MTIMECMP_H() << 32) | MTIMECMP_L());
	} else { // Other peripheral
		mtime_set_counter((((uint64_t)MTIMECMP_H() << 32) | MTIMECMP_L())
				- (lpm_var->remain_time_cnt >> 1));
	}
}
#endif
