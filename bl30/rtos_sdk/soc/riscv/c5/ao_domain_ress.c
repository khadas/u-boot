/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "FreeRTOS.h"
#include "ao_domain_ress.h"
#include "common.h"
#include "soc.h"
#include "suspend.h"
#include "n200_func.h"
#include "timer_source.h"
#include "n200_pso.h"
#include "meson-pm.h"
#include "board_common.h"
#include "gpio.h"

#define UNUSED(x) ((void)(x))
#define WREG32(addr, val)			(REG32(addr) = (val))
// #define RTC_SELFTEST	1

int __lpm_flag;

/*
 * Override the weak function from n200_pso.c to check NO_32K bit
 * in SYS_DEEP_MODE register.
 * Return non-zero to skip 32K clock switch during PSO.
 */
int pso_skip_32k(void)
{
	return GET_MODULE_VAL(NO_32K, SYS_DEEP_MODE);
}

static inline void ao_domain_set_lpm_flag(void)
{
	__lpm_flag = 1;
}

static inline void ao_domain_clr_lpm_flag(void)
{
	__lpm_flag = 0;
}

#define DBG_REG(r)	printf("%s:0x%x\n", #r, REG32(r))

static inline void dump_register(void)
{
	DBG_REG(AO_CLKCTRL_TIMEBASE_CTRL0);
	DBG_REG(AO_CLKCTRL_OSCIN_CTRL);
}

static inline void delay_ms_osc32k(int n)
{
	int i;

#define OSC32K_DELAY_CELL_1MS	2

	for (i = 0; i < OSC32K_DELAY_CELL_1MS * n; i++)
		;
}

/*
 * AO_CLKCTRL_OSCIN_CTRL
 *
 * +-------+-----+-------------------------------------------+
 * | Bits  | R/W | Description                               |
 * +-------+-----+-------------------------------------------+
 * | [4]   | R/W | 24M xtal_osc:                             |
 * |       |     |  0 : Disable                              |
 * |       |     |  1 : Enable                               |
 * +-------+-----+-------------------------------------------+
 * | [3:2] | R/W | Oscin32k_real sel:                        |
 * |       |     |  00 : select rough_32k_clk                |
 * |       |     |  01 : select sys_oscin32k_i from 32k xtal |
 * |       |     |  1x : gpio_clk_32k                        |
 * +-------+-----+-------------------------------------------+
 * | [1]   | R/W | sys_oscin_i sel                           |
 * |       |     |  0 : select sys_oscin24M_i                |
 * |       |     |  1 : select oscin32k_real                 |
 * +-------+-----+-------------------------------------------+
 * | [0]   | R/W | rtc_sys_clk sel                           |
 * |       |     |  0 : select rtc_oscin_clk                 |
 * |       |     |  1 : select cts_sys_clk                   |
 * +-------+-----+-------------------------------------------+
 */
static uint32_t ao_clk_gate;
inline void aoclk_to_32k(void)
{
	/* Save aodomain clk gate */
	ao_clk_gate = REG32(AO_CLKCTRL_AOCLK_CTRL);
	REG32(AO_CLKCTRL_AOCLK_CTRL) = AO_CLK_ALWAYS_ON();

	/* Switch time base */
	REG32_UPDATE_BITS(AO_CLKCTRL_TIMEBASE_CTRL0,
			GENMASK(31, 24) | GENMASK(9, 8),
			(0 << 24) | (1 << 8));
	/* Switch aoclk to 32k */
	REG32_UPDATE_BITS(AO_CLKCTRL_OSCIN_CTRL, GENMASK(1, 0), (0x3 << 0));
	/* disable sys osc 24M */
	REG32_CLR_BITS(AO_CLKCTRL_OSCIN_CTRL, BIT(4));
}

inline void aoclk_to_24m(void)
{
	/* Switch aoclk to 24M */
	REG32_SET_BITS(AO_CLKCTRL_OSCIN_CTRL, BIT(4));
	delay_ms_osc32k(2);
	REG32_UPDATE_BITS(AO_CLKCTRL_OSCIN_CTRL, GENMASK(1, 0),  BIT(0));
	REG32_CLR_BITS(AO_CLKCTRL_TIMEBASE_CTRL0, GENMASK(31, 24) | GENMASK(9, 8));
	REG32(AO_CLKCTRL_AOCLK_CTRL) = ao_clk_gate;
}

inline void aoclk_to_sysclk(void)
{
	REG32_SET_BITS(AO_CLKCTRL_OSCIN_CTRL, BIT(4));
	REG32_CLR_BITS(AO_CLKCTRL_OSCIN_CTRL, GENMASK(1, 0));
	REG32_CLR_BITS(AO_CLKCTRL_TIMEBASE_CTRL0, GENMASK(31, 24) | GENMASK(9, 8));
}

static void init_ao_pwrctrl_fsm_32k(void)
{
	// wait 600000ns/600us for cpu power-down itself
	//sel pwr_on and str_on pinmux
	/* unit 32us */
	REG32(AO_PWRCTRL_OFF_DLY0) = 3;
	REG32(AO_PWRCTRL_OFF_DLY1) = 3;
	REG32(AO_PWRCTRL_OFF_DLY2) = 3;
	REG32(AO_PWRCTRL_ON_DLY1) = 1;
	REG32(AO_PWRCTRL_ON_DLY2) = 1;
	// iso off
	if (GET_SOC_VERSION() == SOC_VERSION_REV_A)
		REG32_CLR_BITS(AO_PWRCTRL_MODE, BIT(20));
}

#define PWR_EE_ON   0
#define PWR_EE_OFF  3

#define AOPWR_REG(r)	printf("%s:0x%x\n", #r, REG32(r))

static void wait_ao_pwrctrl_fsm(uint32_t pwr_state)
{
#define PWR_STATE_MASK	GENMASK(2, 0)
	printf("Wait for ao_power %s done\n",
			(pwr_state == PWR_EE_ON) ? "on" : "off");
	while ((REG32(AO_PWRCTRL_PWR_STS) & PWR_STATE_MASK) != pwr_state) {
		AOPWR_REG(AO_PWRCTRL_PWR_ACK0);
		AOPWR_REG(AO_PWRCTRL_PWR_OFF0);
		AOPWR_REG(AO_PWRCTRL_ISO_EN0);
		AOPWR_REG(AO_PWRCTRL_FOCRST0);
		AOPWR_REG(AO_PWRCTRL_OFF_DLY0);
		AOPWR_REG(AO_PWRCTRL_OFF_DLY1);
		AOPWR_REG(AO_PWRCTRL_OFF_DLY2);
		AOPWR_REG(AO_PWRCTRL_ON_DLY1);
		AOPWR_REG(AO_PWRCTRL_ON_DLY2);
		AOPWR_REG(AO_PWRCTRL_MODE);
		AOPWR_REG(AO_PWRCTRL_SHUT_DN);
		AOPWR_REG(AO_PWRCTRL_SW_COUNT0);
		AOPWR_REG(AO_PWRCTRL_SW_COUNT1);
		AOPWR_REG(AO_PWRCTRL_MEM_PD0);
		AOPWR_REG(AO_PWRCTRL_PWRUP_AOCPU);
		AOPWR_REG(AO_PWRCTRL_PWR_STS);
		udelay(100);
	}
	printf("RTC pwr_ctrl Switching Done!!\n");
}

static void trigger_fsm_start_off(void)
{
	/* control secure sram to enter retention mode when ee domain power off */
	REG32(AO_SEC_RAM_REFRESH_DIS) = 0x1;  //
	REG32(AO_PWRCTRL_SHUT_DN) = 0x1;

	// Counter increases 1
	REG32(AO_PWRCTRL_SW_COUNT0) += 1;
	wait_ao_pwrctrl_fsm(PWR_EE_OFF);
}

static void trigger_fsm_start_on(void)
{
	REG32(AO_PWRCTRL_PWRUP_AOCPU) = 1;
	wait_ao_pwrctrl_fsm(PWR_EE_ON);
	REG32(AO_PWRCTRL_PWRUP_AOCPU) = 0;
}

/***********************FOR DEBUG*************************************************/
#ifdef RTC_SELFTEST
static inline uint32_t GraytoDecimal(uint32_t x)
{
	uint32_t y = x;

	while (x >>= 1)
		y ^= x;

	return y;
}

static inline uint32_t DecimaltoGray(uint32_t x)
{
	return x ^ (x >> 1);
}

static inline void start_rtc_timer(void)
{
#ifdef RTC_CLK_SRC_USE_24M
	/*
	 * BIT[4] : test_bypass (fast mode for 1Hz)
	 * BIT[8] : osc_sel 24M
	 * BIT[12]: Enable RTC
	 */
	REG32_SET_BITS(AO_RTC_CTRL, BIT(8) | BIT(4));
	REG32_SET_BITS(AO_RTC_OSCIN_CTRL0, BIT(31));
#else
	REG32_SET_BITS(AO_RTC_CTRL, BIT(4));
#endif
	udelay(100);
	REG32_SET_BITS(AO_RTC_CTRL, BIT(12));
	udelay(100);
}

static inline void rtc_int_enable(int id)
{
	if (id >= RTC_MAX_ID)
		return;

	REG32_CLR_BITS(AO_RTC_INT_MASK, BIT(id));
}

static inline void rtc_int_disable(int id)
{
	if (id >= RTC_MAX_ID)
		return;

	REG32_SET_BITS(AO_RTC_INT_MASK, BIT(id));
}

static uint32_t get_rtc_time(void)
{
	return GraytoDecimal(REG32(AO_RTC_REAL_TIME));
}

static void start_alarm(int id, uint32_t time)
{
	if (id >= 2)
		return;

	REG32_SET_BITS(AO_RTC_CTRL, BIT(id));
	switch (id) {
	case 0:
		REG32(AO_RTC_ALARM0_REG) = DecimaltoGray(time);
		break;
	case 1:
		 REG32(AO_RTC_ALARM1_REG) = DecimaltoGray(time);
		break;
	}
}

#define RTC_REG(r) printf("%s:0x%x\n", #r, REG32(r))

static void cfg_awake_source(void)
{
#define ALARM_CNT	100000
	start_rtc_timer();
	rtc_int_enable(0);
	rtc_int_enable(1);

	// start alarm irq
	uint32_t rtc_time = get_rtc_time();

	start_alarm(0, rtc_time + ALARM_CNT);
}


/* For self test */
static inline void set_wakeup_trigger(void)
{
	EnableIrq(IRQ_NUM_RTC);
	cfg_awake_source();
}

static inline void clr_wakeup_trigger(void)
{
	DisableIrq(IRQ_NUM_RTC);
}

#endif

#ifdef GPIO_CONTROL
static padctrl_context_t saved_padctrl_context;
void save_padctrl_registers(void)
{
	int i;

	// save AO MUX (0-6)
	for (i = AO_MUX_START_IDX; i <= AO_MUX_END_IDX; i++)
		saved_padctrl_context.ao_mux_regs[i] = REG32(AO_REG_ADDR(i));

	// save AO LOCK/PROT MUX1
	saved_padctrl_context.ao_lock_mux1 = REG32(AO_REG_ADDR(AO_LOCK_MUX1_IDX));
	saved_padctrl_context.ao_prot_mux1 = REG32(AO_REG_ADDR(AO_PROT_MUX1_IDX));

	// save GPIOAO IRQ CTRL (0-12)
	for (i = AO_IRQ_START_IDX; i <= AO_IRQ_END_IDX; i++)
		saved_padctrl_context.ao_irq_ctrl[i - AO_IRQ_START_IDX] = REG32(AO_REG_ADDR(i));

	// save AO LOCK/PROT MUX0
	saved_padctrl_context.ao_lock_mux0 = REG32(AO_REG_ADDR(AO_LOCK_MUX0_IDX));
	saved_padctrl_context.ao_prot_mux0 = REG32(AO_REG_ADDR(AO_PROT_MUX0_IDX));
	saved_padctrl_context.ao_misc_ctrl0 = REG32(AO_REG_ADDR(AO_PROT_MISC_CTRL0_IDX));

	// save GPIOAO CTRL (I, O, OEN, PULL_EN, PULL_UP, DS, LOCK, PROT)
	for (i = AO_GPIO_START_IDX; i <= AO_GPIO_END_IDX; i++)
		saved_padctrl_context.ao_gpio_ctrl[i - AO_GPIO_START_IDX] = REG32(AO_REG_ADDR(i));

	// save GPIOF CTRL (I, O, OEN, PULL_EN, PULL_UP, DS, LOCK, PROT)
	for (i = GPIOF_START_IDX; i <= GPIOF_END_IDX; i++)
		saved_padctrl_context.gpiof_ctrl[i - GPIOF_START_IDX] = REG32(AO_REG_ADDR(i));

	printf("PADCTRL registers saved.\n");
}

void restore_padctrl_registers(void)
{
	int i;

	// restore AO LOCK/PROT MUX0
	REG32(AO_REG_ADDR(AO_PROT_MISC_CTRL0_IDX)) = saved_padctrl_context.ao_misc_ctrl0;
	REG32(AO_REG_ADDR(AO_LOCK_MUX0_IDX)) = saved_padctrl_context.ao_lock_mux0;
	REG32(AO_REG_ADDR(AO_PROT_MUX0_IDX)) = saved_padctrl_context.ao_prot_mux0;

	// restore AO LOCK/PROT MUX1
	REG32(AO_REG_ADDR(AO_LOCK_MUX1_IDX)) = saved_padctrl_context.ao_lock_mux1;
	REG32(AO_REG_ADDR(AO_PROT_MUX1_IDX)) = saved_padctrl_context.ao_prot_mux1;

	// restore AO MUX (0-6)
	for (i = AO_MUX_START_IDX; i <= AO_MUX_END_IDX; i++)
		REG32(AO_REG_ADDR(i)) = saved_padctrl_context.ao_mux_regs[i];

	// restore GPIOAO IRQ CTRL (0-12)
	for (i = AO_IRQ_START_IDX; i <= AO_IRQ_END_IDX; i++)
		REG32(AO_REG_ADDR(i)) = saved_padctrl_context.ao_irq_ctrl[i - AO_IRQ_START_IDX];

	// restore GPIOAO CTRL (O, OEN, PULL_EN, PULL_UP, DS, LOCK, PROT)
	for (i = AO_GPIO_START_IDX + 1; i <= AO_GPIO_END_IDX; i++)
		REG32(AO_REG_ADDR(i)) = saved_padctrl_context.ao_gpio_ctrl[i - AO_GPIO_START_IDX];
	// restore GPIOAO_I
	REG32(AO_REG_ADDR(AO_GPIO_START_IDX)) = saved_padctrl_context.ao_gpio_ctrl[0];

	// restore GPIOF CTRL (O, OEN, PULL_EN, PULL_UP, DS, LOCK, PROT)
	for (i = GPIOF_START_IDX + 1; i <= GPIOF_END_IDX; i++)
		REG32(AO_REG_ADDR(i)) = saved_padctrl_context.gpiof_ctrl[i - GPIOF_START_IDX];
	// restore GPIOF_I
	REG32(AO_REG_ADDR(GPIOF_START_IDX)) = saved_padctrl_context.gpiof_ctrl[0];

	printf("PADCTRL registers restored.\n");
}
#endif

int ao_domain_suspend(int shutdown_flag)
{
	(void) shutdown_flag;

	init_ao_pwrctrl_fsm_32k();
	if (GET_MODULE_VAL(EE_PWR_DN, SYS_DEEP_MODE) || shutdown_flag) {
		aoclk_to_24m();
		trigger_fsm_start_off();
	} else {
		printf("EE not off, don't enable iso.\n");
	}
	ao_domain_set_lpm_flag();

	/* For wakeup self-test */
#ifdef RTC_SELFTEST
	set_wakeup_trigger();
#endif

	return 0;
}

int ao_domain_resume(int shutdown_flag)
{
	(void) shutdown_flag;

#ifdef RTC_SELFTEST
	clr_wakeup_trigger();
#endif
	dump_register();
	ao_domain_clr_lpm_flag();
	if (GET_MODULE_VAL(EE_PWR_DN, SYS_DEEP_MODE) || shutdown_flag)
		trigger_fsm_start_on();
	else
		printf("EE not off, don't enable iso.\n");

	return 0;
}
