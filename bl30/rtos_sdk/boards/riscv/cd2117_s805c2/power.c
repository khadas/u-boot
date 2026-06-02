/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "common.h"
#include "soc.h"
#include "timer_source.h"
#include "wakeup.h"
#include "power.h"
#ifdef CONFIG_STR
#include "suspend.h"
#include "suspend_err.h"
#endif
#ifdef CONFIG_IR
#include "ir.h"
#endif
#ifdef CONFIG_ETHERNET
#include "eth.h"
#endif
#ifdef CONFIG_GPIO
#include "gpio.h"
#endif
#ifdef CONFIG_PWM
#include "pwm.h"
#include "pwm_plat.h"
#endif
#ifdef CONFIG_KEY
#include "keypad.h"
#endif
#ifdef CONFIG_WATCHDOG
#include "watchdog.h"
#endif
#ifdef CONFIG_MAILBOX
#include "mailbox-api.h"
#endif
#ifdef CONFIG_CEC
#include "hdmi_cec.h"
#endif
#ifdef CONFIG_STICK_MEM
#include "stick_mem.h"
#endif

#include "suspend_debug.h"
#if BL30_SUSPEND_DEBUG_EN
#include "suspend_debug_s1b.h"
#include "vrtc.h"
#endif

static int vdd_ee;

#ifdef CONFIG_IR
static struct IRPowerKey prvPowerKeyList[] = {
	{ 0xef10fe01, IR_NORMAL }, /* ref tv pwr */
	{ 0xff00fe03, IR_NORMAL }, /* sei rcu pwr */
	{ 0xba45bd02, IR_NORMAL }, /* small ir pwr */
	{ 0xef10fb04, IR_NORMAL }, /* old ref tv pwr */
	{ 0xe51afb04, IR_NORMAL },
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
#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
#endif
#ifdef CONFIG_WATCHDOG
	vSetWdtFlag();
	vWatchdogEnable();
#endif

#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_IR_WAKEUP_MASK))
#endif
#ifdef CONFIG_IR
	/*enable device & wakeup source interrupt*/
		vIRInit(MODE_HARD_NEC, GPIOD_2, PIN_FUNC1, prvPowerKeyList,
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

#ifdef CONFIG_ETHERNET
	vETHInit();
#endif

#ifdef CONFIG_CEC_WAKEUP
	vCECInit();
#endif

#ifdef CONFIG_GPIO
	vBackupAndClearGpioIrqReg();
	vGpioIRQInit();
#endif

#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_SARADC_WAKEUP_MASK))
#endif
#ifdef CONFIG_KEY
		vKeyPadInit();
#endif
#if BL30_SUSPEND_DEBUG_EN
	else
		printf("skip SARADC wakeup\n");

	exit_func_print();
#endif
}

void str_hw_disable(void)
{
#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
#endif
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
#ifdef CONFIG_KEY
		vKeyPadDeinit();
#endif

#ifdef CONFIG_GPIO
	vRestoreGpioIrqReg();
#endif

#ifdef CONFIG_WATCHDOG
	vWatchdogDisable();
	vClrWdtFlag();
#endif

#if BL30_SUSPEND_DEBUG_EN
	exit_func_print();
#endif
}

#define DVB_PWR_EN_GPIO	GPIO_TEST_N
#define VCC5V_GPIO	GPIOD_8
#define DDR_EN_GPIO	GPIOD_9

u32 str_power_on(int shutdown_flag)
{
	int ret;

	(void)shutdown_flag;
#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
	if (!IS_EN(BL30_SKIP_POWER_SWITCH)) {
#endif
		/***restore vdd_ee val***/
		ret = vPwmMesonsetvoltage(VDDEE_VOLT, vdd_ee);
		if (ret < 0)
			return PWR_ERROR_VDDEE;

		if (shutdown_flag) {
			/***power on WOL&VAD*** vddq power issue ? */
			ret = xGpioSetDir(DDR_EN_GPIO, GPIO_DIR_OUT);
			if (ret < 0)
				printf("vad_en set gpio dir fail\n");
			ret = xGpioSetValue(DDR_EN_GPIO, GPIO_LEVEL_HIGH);
			if (ret < 0)
				printf("vad_en gpio val fail\n");
		}
		/***power on vcc3.3v en***/
		ret = xGpioSetDir(DVB_PWR_EN_GPIO, GPIO_DIR_OUT);
		if (ret < 0)
			return PWR_ERROR_VCC3V3;

		ret = xGpioSetValue(DVB_PWR_EN_GPIO, GPIO_LEVEL_LOW);
		if (ret < 0)
			return PWR_ERROR_VCC3V3;

		/***power on vcc_5v***/
		ret = xGpioSetDir(VCC5V_GPIO, GPIO_DIR_OUT);
		if (ret < 0)
			return PWR_ERROR_VCC5V;

		ret = xGpioSetValue(VCC5V_GPIO, GPIO_LEVEL_HIGH);
		if (ret < 0)
			return PWR_ERROR_VCC5V;

		/*Wait POWERON_VDDCPU_DELAY for VDDCPU stable*/
		vTaskDelay(POWERON_VDDCPU_DELAY);

		printf("vddcpu on\n");
#if BL30_SUSPEND_DEBUG_EN
	}
	dump_cpu_fsm_regs();
	show_pwm_regs();
	exit_func_print();
#endif
	return 0;
}

u32 str_power_off(int shutdown_flag)
{
	int ret;

	(void)shutdown_flag;
#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
	if (!IS_EN(BL30_SKIP_POWER_SWITCH)) {
#endif
		/***power off vcc_5v***/
		ret = xGpioSetDir(VCC5V_GPIO, GPIO_DIR_OUT);
		if (ret < 0)
			return PWR_ERROR_VCC5V;

		ret = xGpioSetValue(VCC5V_GPIO, GPIO_LEVEL_LOW);
		if (ret < 0)
			return PWR_ERROR_VCC5V;

		if (shutdown_flag) {
			/***power off wol &vad*** cause vddq issue ? */
			ret = xGpioSetDir(DDR_EN_GPIO, GPIO_DIR_OUT);
			if (ret < 0)
				printf("vad_en set gpio dir fail\n");
			ret = xGpioSetValue(DDR_EN_GPIO, GPIO_LEVEL_LOW);
			if (ret < 0)
				printf("vad_en gpio val fail\n");
		}
		/***power off vcc3.3v en***/
		ret = xGpioSetDir(DVB_PWR_EN_GPIO, GPIO_DIR_OUT);
		if (ret < 0)
			return PWR_ERROR_VCC3V3;

		ret = xGpioSetValue(DVB_PWR_EN_GPIO, GPIO_LEVEL_HIGH);
		if (ret < 0)
			return PWR_ERROR_VCC3V3;

		/***set vdd_ee val***/
		vdd_ee = vPwmMesongetvoltage(VDDEE_VOLT);
		if (vdd_ee < 0)
			return PWR_ERROR_VDDEE;

		ret = vPwmMesonsetvoltage(VDDEE_VOLT, 870);
		if (ret < 0)
			return PWR_ERROR_VDDEE;

		printf("Power down.\n");
#if BL30_SUSPEND_DEBUG_EN
	} else
		printf("skip power switch\n");
	dump_cpu_fsm_regs();
	show_pwm_regs();
	exit_func_print();
#endif
	return 0;
}
