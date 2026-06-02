/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include "FreeRTOS.h"
#include "common.h"
#include "gpio.h"
#include "ir.h"
#include "eth.h"
#include "soc.h"
#include "suspend.h"
#include "task.h"
#include "gpio.h"
#include "pwm.h"
#include "pwm_plat.h"
#include "keypad.h"
#include "timer_source.h"
#include "power.h"
#include "mailbox-api.h"
#include "suspend_debug.h"
#if BL30_SUSPEND_DEBUG_EN
#include "suspend_debug_s6.h"
#endif
#include "suspend_err.h"
#include "rtc.h"
#include "board_common.h"
#include "stick_mem.h"
#include "dsp.h"
#include "hdmi_cec.h"
#include "ao_domain_ress.h"

#define PXP_ENV 1

#if (!PXP_ENV)
GE_GPIO_CTRL(VCC3V3_CSI_DVB, GPIO_INVALID, INVERT) // TODO: module owner must check!
GE_GPIO_CTRL(VCC_5V, GPIOH_7, NOINVERT)
GE_GPIO_CTRL(VCC_5V_HDMI, GPIOH_6, NOINVERT)
HIZ_GPIO_CTRL(VCC_5V_USB, GPIO_INVALID) // TODO: module owner must check!
GE_GPIO_CTRL(VDDCPU, GPIO_TEST_N, NOINVERT)
#endif

#ifdef CONFIG_IR
static struct IRPowerKey prvPowerKeyList[] = {
	{ 0xef10fe01, IR_NORMAL }, /* ref tv pwr */
	{ 0xba45bd02, IR_NORMAL }, /* small ir pwr */
	{ 0xef10fb04, IR_NORMAL }, /* old ref tv pwr */
	{ 0xf20dfe01, IR_NORMAL },
	{ 0xe51afb04, IR_NORMAL },
	{ 0xde217788, IR_NORMAL },
	{ 0x3ac5bd02, IR_CUSTOM },
	{}
};

static void vIRHandler(struct IRPowerKey *pkey)
{
	uint32_t buf[4] = { 0 };

	if (pkey->type == IR_NORMAL)
		buf[0] = REMOTE_WAKEUP;
	else if (pkey->type == IR_CUSTOM)
		buf[0] = REMOTE_CUS_WAKEUP;

	stick_mem_write(STICK_IR_WAKEUP_KEY, pkey->code);
	/* do sth below  to wakeup*/
	STR_Wakeup_src_Queue_Send_FromISR(buf);
};
#endif

void str_hw_init(void)
{
#if (PXP_ENV)
	printf("%s:Run in PXP env, return directly..\n", __func__);
#else
#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
	/*enable device & wakeup source interrupt*/
	if (!IS_EN(BL30_IR_WAKEUP_MASK))
#endif
#ifdef CONFIG_IR
		vIRInit(MODE_HARD_NEC, GPIOF_3, PIN_FUNC1, prvPowerKeyList,
			ARRAY_SIZE(prvPowerKeyList), vIRHandler);
#endif
#if BL30_SUSPEND_DEBUG_EN
	else
		printf("skip IR wakeup\n");

	if (IS_EN(BL30_RTC_WAKEUP_MASK)) {
		printf("skip RTC wakeup\n");
		vRtcAlarmClr();
	}
#endif

#ifdef CONFIG_CEC_WAKEUP
	vCECInit();
#endif

	vBackupAndClearGpioIrqReg();
	vGpioIRQInit();

#ifdef CONFIG_ETHERNET
	vETHInit();
#endif

#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_SARADC_WAKEUP_MASK))
#endif
		vKeyPadInit();
#if BL30_SUSPEND_DEBUG_EN
	else
		printf("skip SARADC wakeup\n");
#endif

	vDSPVadWakeupInit();
#if BL30_SUSPEND_DEBUG_EN
	exit_func_print();
#endif
#endif
}

void str_hw_disable(void)
{
#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
#endif

#if (PXP_ENV)
	printf("%s:Run in PXP env, return directly..\n", __func__);
#else
	/*disable wakeup source interrupt*/
#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_IR_WAKEUP_MASK))
#endif
#ifdef CONFIG_IR
		vIRDeint();
#endif

#ifdef CONFIG_ETHERNET
	vETHDeint();
#endif

#ifdef CONFIG_CEC_WAKEUP
	vCECDeinit();
#endif

#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_SARADC_WAKEUP_MASK))
#endif
		vKeyPadDeinit();

	vRestoreGpioIrqReg();
	vDSPVadWakeupDeinit();

#if BL30_SUSPEND_DEBUG_EN
	exit_func_print();
#endif
#endif
}

#define STEP_VOL	30  // 30mV steps

static u32 __vddee_and_vddddr_ctrl(int *cur_vol, int target)
{
	int ret;
	int ee_vol, ddr_vol;
	int step;

	/* 1. If VDD_DDR does not exist, only set the vol of vddee */
	ee_vol = vPwmMesongetvoltage(VDDEE_VOLT);
	if (ee_vol < 0) {
		*cur_vol = 0;
		return PWR_ERROR_VDDEE;
	}
	*cur_vol = ee_vol;

	ddr_vol = vPwmMesongetvoltage(VDDDDR_VOLT);
	if (ddr_vol < 0) {
		ret = vPwmMesonsetvoltage(VDDEE_VOLT, target);
		if (ret < 0)
			return PWR_ERROR_DDR_EN + PWR_ERROR_VDDEE;

		goto DONE;
	}

	/* 2. Adjust target voltage, step by step.
	 * NOTE: Assumes VDDEE and VDDDDR voltages are the same.
	 */
	step = (ee_vol > target) ? 0 - STEP_VOL : STEP_VOL;

	while (ee_vol != target) {
		ee_vol += step;
		if (step < 0)
			ee_vol = ee_vol < target ? target : ee_vol;
		else
			ee_vol = ee_vol > target ? target : ee_vol;

		ret = vPwmMesonsetvoltage(VDDEE_VOLT, ee_vol);
		if (ret < 0)
			return PWR_ERROR_VDDEE + PWR_ERROR_FLAG_STEP;


		ret = vPwmMesonsetvoltage(VDDDDR_VOLT, ee_vol);
		if (ret < 0)
			return PWR_ERROR_DDR_EN + PWR_ERROR_FLAG_STEP;

//		printf("ee&ddr cur vol [%d], target vol [%d]\n", ee_vol, target);
//		vTaskDelay(pdMS_TO_TICKS(3000));
	}

DONE:
	return 0;
}

static int vdd_ee;
#define VDDEE_STR_VOLT	710 // 710mv for tsmc 6nm

static u32 vddee_and_vddddr_ctrl(int is_suspend)
{
	if (is_suspend)
		return __vddee_and_vddddr_ctrl(&vdd_ee, VDDEE_STR_VOLT);
	else
		return __vddee_and_vddddr_ctrl(&vdd_ee, vdd_ee);
}

u32 str_power_on(int shutdown_flag)
{
#if (!PXP_ENV)
	u32 ret = 0;

	(void)shutdown_flag;
#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
	if (!IS_EN(BL30_SKIP_POWER_SWITCH)) {
#endif
		VDDCPU_on();

		ret = vddee_and_vddddr_ctrl(0);

		VCC3V3_CSI_DVB_on();

		VCC_5V_on();
		VCC_5V_USB_on();

		/*Wait POWERON_VDDCPU_DELAY for VDDCPU stable*/
		vTaskDelay(POWERON_VDDCPU_DELAY);

		printf("vddcpu on\n");
#if BL30_SUSPEND_DEBUG_EN
	}
	/* size over load */
	dump_cpu_fsm_regs();
	show_pwm_regs();
	exit_func_print();
#endif
	return ret;
#else
	(void)vddee_and_vddddr_ctrl;
	(void) shutdown_flag;
	printf("%s:Run in PXP env, return directly..\n", __func__);
	ao_domain_resume(0);
	return 0;
#endif
}

u32 str_power_off(int shutdown_flag)
{
#if (PXP_ENV)
	(void) shutdown_flag;
	printf("%s:Run in PXP env, return directly..\n", __func__);
	ao_domain_suspend(0);
	return 0;
#else
	u32 ret = 0;

	(void)shutdown_flag;
#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
	if (!IS_EN(BL30_SKIP_POWER_SWITCH)) {
#endif
		VCC_5V_USB_off();
		VCC_5V_off();
		VCC3V3_CSI_DVB_off();

		if (shutdown_flag)
			VCC_5V_HDMI_off();

		ret = vddee_and_vddddr_ctrl(1);

		/***power off A510 vdd_cpu***/
		VDDCPU_off();

		printf("Power down\n");
#if BL30_SUSPEND_DEBUG_EN
	} else
		printf("skip power switch\n");
	dump_cpu_fsm_regs();
	show_pwm_regs();
	exit_func_print();
#endif
	return ret;
#endif
}
