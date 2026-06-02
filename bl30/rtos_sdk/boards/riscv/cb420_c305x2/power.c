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
#include "watchdog.h"
#include "mailbox-api.h"
#include "suspend_debug.h"
#if BL30_SUSPEND_DEBUG_EN
#include "suspend_debug_s6.h"
#endif
#include "suspend_err.h"
#include "rtc.h"
#include "board_common.h"
#include "stick_mem.h"
#include "ao_domain_ress.h"
#include "meson-pm.h"

#ifdef CONFIG_SED
#include "sed.h"
#endif

GE_GPIO_CTRL(AVDD1V8, GPIOAO_23, NOINVERT)
GE_GPIO_CTRL(AVDD33, GPIOAO_25, NOINVERT)
// GE_GPIO_CTRL(STR_EN, GPIOAO_16, NOINVERT)
GE_GPIO_CTRL(PWR_UP_EN, GPIOAO_24, NOINVERT)
INPUT_DIS_GPIO_CTRL(GPIOAO_0);
INPUT_DIS_GPIO_CTRL(GPIOAO_1);
INPUT_DWN_GPIO_CTRL(GPIOAO_2);
INPUT_DWN_GPIO_CTRL(GPIOAO_3);
INPUT_DWN_GPIO_CTRL(GPIOAO_4);
INPUT_DWN_GPIO_CTRL(GPIOAO_5);
INPUT_UP_GPIO_CTRL(GPIOAO_6);
INPUT_DWN_GPIO_CTRL(GPIOAO_7);
#ifndef CONFIG_AO_AE
INPUT_DWN_GPIO_CTRL(GPIOAO_8);
#endif
INPUT_DWN_GPIO_CTRL(GPIOAO_9);
INPUT_DWN_GPIO_CTRL(GPIOAO_10);
INPUT_DWN_GPIO_CTRL(GPIOAO_11);
INPUT_DWN_GPIO_CTRL(GPIOAO_12);
INPUT_DWN_GPIO_CTRL(GPIOAO_14);
INPUT_DWN_GPIO_CTRL(GPIOAO_15);
// INPUT_DWN_GPIO_CTRL(GPIOAO_16);

INPUT_DWN_GPIO_CTRL(GPIOAO_18);
#ifndef CONFIG_WIFI_BT_WAKE
INPUT_DWN_GPIO_CTRL(GPIOAO_13);
INPUT_DWN_GPIO_CTRL(GPIOAO_17);
INPUT_DWN_GPIO_CTRL(GPIOAO_19);
#endif

INPUT_DWN_GPIO_CTRL(GPIOAO_20);
INPUT_DWN_GPIO_CTRL(GPIOAO_21);
INPUT_DWN_GPIO_CTRL(GPIOAO_22);

INPUT_DWN_GPIO_CTRL(GPIOF_0);
INPUT_DWN_GPIO_CTRL(GPIOF_1);
INPUT_DWN_GPIO_CTRL(GPIOF_2);
INPUT_DWN_GPIO_CTRL(GPIOF_3);
INPUT_DWN_GPIO_CTRL(GPIOF_4);
INPUT_DWN_GPIO_CTRL(GPIOF_5);
INPUT_DWN_GPIO_CTRL(GPIOF_6);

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

static void gpio_lowpower_config(void)
{
	if (!GET_MODULE_VAL(EE_PWR_DN, SYS_DEEP_MODE))
		return;

	GPIOAO_0_input_DIS();
	GPIOAO_1_input_DIS();
	GPIOAO_2_input_DWN();
	GPIOAO_3_input_DWN();
	GPIOAO_4_input_DWN();
	GPIOAO_5_input_DWN();
	GPIOAO_6_input_UP();
	GPIOAO_7_input_DWN();
#ifndef CONFIG_AO_AE
	GPIOAO_8_input_DWN();
#endif
	GPIOAO_9_input_DWN();
	GPIOAO_10_input_DWN();
	GPIOAO_11_input_DWN();
	GPIOAO_12_input_DWN();
#ifndef CONFIG_WIFI_BT_WAKE
	GPIOAO_13_input_DWN();
	GPIOAO_17_input_DWN();
	GPIOAO_19_input_DWN();
#endif
	GPIOAO_14_input_DWN();
	GPIOAO_15_input_DWN();
	GPIOAO_20_input_DWN();
	GPIOAO_21_input_DWN();
	GPIOAO_22_input_DWN();
	GPIOF_2_input_DWN();
	GPIOF_3_input_DWN();
	GPIOF_4_input_DWN();
	GPIOF_5_input_DWN();
	GPIOF_6_input_DWN();
}

void str_hw_init(void)
{
#if defined(CONFIG_WATCHDOG)
	vSetWdtFlag();
	vWatchdogEnable();
#endif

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
#endif
	vRtcEnableIrq();
#if BL30_SUSPEND_DEBUG_EN
	if (IS_EN(BL30_RTC_WAKEUP_MASK)) {
		printf("skip RTC wakeup\n");
		vRtcDisableIrq();
	}
#endif

	vBackupAndClearGpioIrqReg();
	vGpioIRQInit();

#ifdef CONFIG_ETHERNET
	vETHInit();
#endif

#ifdef CONFIG_KEY
#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_SARADC_WAKEUP_MASK))
#endif
		vKeyPadInit();
#if BL30_SUSPEND_DEBUG_EN
	else
		printf("skip SARADC wakeup\n");
#endif
#endif

#if BL30_SUSPEND_DEBUG_EN
	exit_func_print();
#endif

#ifdef CONFIG_SED
	vSEDInit();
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
	vRtcDisableIrq();

#ifdef CONFIG_KEY
#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_SARADC_WAKEUP_MASK))
#endif
		vKeyPadDeinit();
#endif

	vRestoreGpioIrqReg();

#if BL30_SUSPEND_DEBUG_EN
	exit_func_print();
#endif

#ifdef CONFIG_SED
	vSEDDeinit();
#endif
#if defined(CONFIG_WATCHDOG)
	vWatchdogDisable();
	vClrWdtFlag();
#endif
}

u32 str_power_on(int shutdown_flag)
{
	u32 ret = 0;
	(void)shutdown_flag;

#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
	if (!IS_EN(BL30_SKIP_POWER_SWITCH)) {
#endif

		if (GET_MODULE_VAL(DDR, SYS_DEEP_MODE) != DDR_NORMAL || shutdown_flag) {
			AVDD1V8_on();
			AVDD33_on();
		}
		if ((GET_MODULE_VAL(EE_PWR_DN, SYS_DEEP_MODE) || shutdown_flag)
			&& (GET_SOC_VERSION() >= SOC_VERSION_REV_B))
			PWR_UP_EN_on();

#ifdef GPIO_CONTROL
		restore_padctrl_registers();
#endif
		ao_domain_resume(shutdown_flag);

		printf("power on\n");
#if BL30_SUSPEND_DEBUG_EN
	}
	/* size over load */
	dump_cpu_fsm_regs();
	show_pwm_regs();
	exit_func_print();
#endif

	return ret;
}

u32 str_power_off(int shutdown_flag)
{
	u32 ret = 0;
	(void)shutdown_flag;

#if BL30_SUSPEND_DEBUG_EN
	enter_func_print();
	if (!IS_EN(BL30_SKIP_POWER_SWITCH)) {
#endif
		ao_domain_suspend(shutdown_flag);
#ifdef GPIO_CONTROL
		save_padctrl_registers();
		gpio_lowpower_config();
#endif
		if (GET_MODULE_VAL(DDR, SYS_DEEP_MODE) != DDR_NORMAL || shutdown_flag) {
			AVDD33_off();
			AVDD1V8_off();
		}
		if ((GET_MODULE_VAL(EE_PWR_DN, SYS_DEEP_MODE) || shutdown_flag)
			&& (GET_SOC_VERSION() >= SOC_VERSION_REV_B))
			PWR_UP_EN_off();

		printf("Power down\n");
#if BL30_SUSPEND_DEBUG_EN
	} else
		printf("skip power switch\n");
	dump_cpu_fsm_regs();
	show_pwm_regs();
	exit_func_print();
#endif
	return ret;
}
