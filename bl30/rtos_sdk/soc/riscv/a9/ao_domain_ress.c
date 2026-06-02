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
#include "meson-pm.h"
#include "board_common.h"
#include "gpio.h"

#define CLK_TEST_32K	(0)
#define RTC_SELF_TEST	(0)
#define UNUSED(x) ((void)(x))

#if (RTC_SELF_TEST)
GE_GPIO_CTRL(LED, GPIOD_11, NOINVERT)
#endif
int __lpm_flag;

static inline void ao_domain_set_lpm_flag(void)
{
	__lpm_flag = 1;
}

static inline void ao_domain_clr_lpm_flag(void)
{
	__lpm_flag = 0;
}

/*
 * AO_CLKCTRL_OSCIN_CTRL
 *   bit[3]: 24M osc en
 */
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

static uint32_t pre_oscin_ctrl_val;
static uint32_t ao_clk_gate;
inline void aoclk_to_32k(void)
{
	/* Save aodomain clk gate */
	ao_clk_gate = REG32(AO_CLKCTRL_AOCLK_CTRL);
	REG32(AO_CLKCTRL_AOCLK_CTRL) = AO_CLK_ALWAYS_ON();

	/*
	 * AO_CLKCTRL_OSCIN_CTRL:
	 * Bit[3]: OSCIN_CTRL  {1} open 24M osc  {0} close
	 * Bit[2]: Osc 32K sel: {1} sel sys_oscin32k_i {0} set rough_32k_clk
	 * Bit[1:0]: osc_sel: {0} sel sys_oscin24M_i {1} sel oscin32k_real {2/3} sel cts_sys_clk
	 */
	pre_oscin_ctrl_val = REG32(AO_CLKCTRL_OSCIN_CTRL);

	/* Switch time base */
	REG32_UPDATE_BITS(AO_CLKCTRL_TIMEBASE_CTRL0,
			GENMASK(31, 24) | GENMASK(9, 8),
			(0 << 24) | (1 << 8));
	/* Switch aoclk to 32k */
	REG32(AO_CLKCTRL_OSCIN_CTRL) = 0x1;
}

static inline void aoclk_to_sysclk(void)
{
	/* Restore aoclk to 24M */
	REG32_UPDATE_BITS(AO_CLKCTRL_OSCIN_CTRL, 0x3 << 0, 2 << 0);
	/* Restore TIMEBASE */
	REG32_CLR_BITS(AO_CLKCTRL_TIMEBASE_CTRL0, GENMASK(31, 24) | GENMASK(9, 8));
}

inline void aoclk_to_24m(void)
{
	/* Switch aoclk to 24M */
	REG32_SET_BITS(AO_CLKCTRL_OSCIN_CTRL, BIT(3));
	delay_ms_osc32k(2);

	REG32(AO_CLKCTRL_OSCIN_CTRL) = pre_oscin_ctrl_val;
	REG32_CLR_BITS(AO_CLKCTRL_TIMEBASE_CTRL0, GENMASK(31, 24) | GENMASK(9, 8));
	REG32(AO_CLKCTRL_AOCLK_CTRL) = ao_clk_gate;
}

inline void aoclk_switch_32k_to_24m(void)
{
	REG32(AO_CLKCTRL_OSCIN_CTRL) = 9;
	delay_ms_osc32k(2);
	REG32(AO_CLKCTRL_OSCIN_CTRL) = BIT(3);
}

static void init_ao_pwrctrl_fsm_32k(void)
{
	// wait 600000ns/600us for cpu power-down itself
	//sel pwr_on and str_on pinmux

	/* Check 32K in pinmux */
	printf("PADCTRL_PIN_MUX_REGAO_2:0x%x\n", REG32(PADCTRL_PIN_MUX_REGAO_2));
	REG32_UPDATE_BITS(PADCTRL_PIN_MUX_REGAO_2,
			GENMASK(19, 16),
			0x3 << 16); // 0x3: CLK_32K_IN
	printf("PADCTRL_PIN_MUX_REGAO_2:0x%x\n", REG32(PADCTRL_PIN_MUX_REGAO_2));

	/* unit 32us */
	REG32(AO_PWRCTRL_OFF_DLY0) = 3;
	REG32(AO_PWRCTRL_OFF_DLY1) = 3;
	REG32(AO_PWRCTRL_OFF_DLY2) = 3;
	REG32(AO_PWRCTRL_ON_DLY1) = 1;
	REG32(AO_PWRCTRL_ON_DLY2) = 1;

	/* Temporary: Disable isolation */
//	REG32_CLR_BITS(AO_PWRCTRL_MODE, BIT(20));
//	printf("AO_PWRCTRL_MODE:0x%x\n", REG32(AO_PWRCTRL_MODE));
}

static void ao_domain_set_ee_reset(void)
{
	/* AO_RESETCTRL_RESET0_LEVEL: BIT[3]--> reset ao to ee */
	REG32_CLR_BITS(AO_RESETCTRL_RESET0_LEVEL, BIT(3));
}

static void ao_domain_clr_ee_reset(void)
{
	/* AO_RESETCTRL_RESET0_LEVEL: BIT[3]--> reset ao to ee */
	REG32_SET_BITS(AO_RESETCTRL_RESET0_LEVEL, BIT(3));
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

static void trigger_fsm_start_on(void)
{
	REG32(AO_PWRCTRL_PWRUP_AOCPU) = 1;
	wait_ao_pwrctrl_fsm(PWR_EE_ON);
	REG32(AO_PWRCTRL_PWRUP_AOCPU) = 0;
}

static void trigger_fsm_start_off(void)
{
	// start fsm to shut down chip_core
	/* control secure sram to enter retention mode when ee domain power off */
	REG32(AO_SEC_RAM_REFRESH_DIS) = 0x1;  //
	REG32(AO_PWRCTRL_SHUT_DN) = 0x1;
	wait_ao_pwrctrl_fsm(PWR_EE_OFF);

	// Counter increases 1
	REG32(AO_PWRCTRL_SW_COUNT0) += 1;
	REG32(AO_PWRCTRL_SW_COUNT1) += 1;
}

/***********************FOR DEBUG*************************************************/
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
	 * BIT[8] : 1: osc_sel 24M  0: osc 32k
	 * BIT[12]: Enable RTC
	 */
	REG32_SET_BITS(AO_RTC_CTRL, BIT(8) | BIT(4));
	REG32_SET_BITS(AO_RTC_OSCIN_CTRL0, BIT(31));
#else
	REG32_CLR_BITS(AO_RTC_CTRL, BIT(8));
//	REG32_SET_BITS(AO_RTC_CTRL, BIT(4));
#endif
#if (!CLK_TEST_32K)
	udelay(100);
#endif
	REG32_SET_BITS(AO_RTC_CTRL, BIT(12));
#if (!CLK_TEST_32K)
	udelay(100);
#endif
}

static inline void rtc_int_enable(int id)
{
	if (id >= RTC_MAX_ID)
		return;

	REG32_CLR_BITS(AO_RTC_INT_MASK, BIT(id));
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

static void dump_rtc_reg_status(void)
{
	RTC_REG(AO_RTC_CTRL);
	RTC_REG(AO_RTC_COUNTER_REG);
	RTC_REG(AO_RTC_ALARM0_REG);
	RTC_REG(AO_RTC_ALARM1_REG);
	RTC_REG(AO_RTC_ALARM2_REG);
	RTC_REG(AO_RTC_ALARM3_REG);
	RTC_REG(AO_RTC_SEC_ADJUST_REG);
	RTC_REG(AO_RTC_WIDEN_VAL);
	RTC_REG(AO_RTC_INT_MASK);
	RTC_REG(AO_RTC_INT_CLR);
	RTC_REG(AO_RTC_OSCIN_CTRL0);
	RTC_REG(AO_RTC_OSCIN_CTRL1);
	RTC_REG(AO_RTC_INT_STATUS);
	RTC_REG(AO_RTC_REAL_TIME);
}

static void clear_alarm(int id)
{
	if (id >= RTC_MAX_ID)
		return;

	REG32_SET_BITS(AO_RTC_INT_CLR, BIT(id));
}

static void cfg_awake_source(void)
{
#if (CLK_TEST_32K)
#define ALARM_CNT	10
#else
#define ALARM_CNT	10
#endif

	REG32_CLR_BITS(RTCCTRL_REG_CTRL1, BIT(0));
	REG32_SET_BITS(RTCCTRL_REG_CTRL1, BIT(0));

	start_rtc_timer();
	rtc_int_enable(0);
	rtc_int_enable(1);

	// start alarm irq
	uint32_t rtc_time = get_rtc_time();

	start_alarm(0, rtc_time + ALARM_CNT);
}

static inline void wake_system_trigger(void)
{
	uint32_t buf[4] = { 0 };

	clear_alarm(0);
	clear_alarm(1);
	REG32_CLR_BITS(RTCCTRL_REG_CTRL1, BIT(0));
	REG32_SET_BITS(RTCCTRL_REG_CTRL1, BIT(0));

	printf("Wake up system by rtc..\n");
	buf[0] = POWER_KEY_WAKEUP;
	STR_Wakeup_src_Queue_Send_FromISR(buf);
}

static void vRTCIntteruptHandler(void)
{
	wake_system_trigger();
}

/* For self test */
static inline void set_wakeup_trigger(void)
{
	UnRegisterIrq(IRQ_NUM_RTC);
	RegisterIrq(IRQ_NUM_RTC, 2, vRTCIntteruptHandler);
	EnableIrq(IRQ_NUM_RTC);
	cfg_awake_source();
}

static inline void clr_wakeup_trigger(void)
{
	DisableIrq(IRQ_NUM_RTC);
	UnRegisterIrq(IRQ_NUM_RTC);
}

int ao_domain_suspend(int flag)
{
	(void) flag;

	printf("deep mode:0x%x\n", SYS_DEEP_MODE);

	/* Switch clk to 32K */
#if (CLK_TEST_32K)
	aoclk_to_32k();
#endif

	if (GET_MODULE_VAL(EE_PWR_DN, SYS_DEEP_MODE)) {
		init_ao_pwrctrl_fsm_32k();

		if (!GET_MODULE_VAL(NO_32K, SYS_DEEP_MODE)) {
			printf("Enable 32K mode.\n");
			ao_domain_set_lpm_flag();
		}

		ao_domain_set_ee_reset();
		trigger_fsm_start_off();
	} else
		printf("EE not off, don't enable iso and reset ee.\n");

	return 0;
}

inline int post_aodomain_suspend(int flag)
{
	UNUSED(flag);
#if (RTC_SELF_TEST)
	LED_on();
	/* For wakeup self-test */
	set_wakeup_trigger();
#else
	UNUSED(set_wakeup_trigger);
#endif
	return 0;
}

inline int pre_aodomain_resume(int flag)
{
	UNUSED(flag);
#if (CLK_TEST_32K)
	aoclk_to_24m();
#endif
	return 0;
}

int ao_domain_resume(int flag)
{
	(void) flag;

#if (RTC_SELF_TEST)
	clr_wakeup_trigger();
#else
	UNUSED(clr_wakeup_trigger);
#endif
	dump_register();
	UNUSED(aoclk_to_sysclk);
	UNUSED(dump_rtc_reg_status);
	ao_domain_clr_lpm_flag();

	if (GET_MODULE_VAL(EE_PWR_DN, SYS_DEEP_MODE)) {
		trigger_fsm_start_on();
		ao_domain_clr_ee_reset();
	}
	else
		printf("EE not off, don't enable iso and reset ee.\n");

	return 0;
}

