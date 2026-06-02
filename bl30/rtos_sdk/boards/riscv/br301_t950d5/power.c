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
#include "hdmi_cec.h"
#include "hdmirx_wake.h"
#include "pm.h"
#include "stick_mem.h"
#include "suspend_debug.h"
#if BL30_SUSPEND_DEBUG_EN
#include "suspend_debug_t6d.h"
#endif
#include "suspend_err.h"
#include "vrtc.h"

#define CONFIG_HDMIRX_PLUGIN_WAKEUP

#define PWR_STATE_WAIT_ON	16

static int vdd_ee;
static int vdd_cpu;

static struct IRPowerKey prvPowerKeyList[] = {
	{ 0xef10fe01, IR_NORMAL }, /* ref tv pwr */
	{ 0xba45bd02, IR_NORMAL }, /* small ir pwr */
	{ 0xef10fb04, IR_NORMAL }, /* old ref tv pwr */
	{ 0xf20dfe01, IR_NORMAL },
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

void check_poweroff_status(void)
{
	const TickType_t xTimeout = pdMS_TO_TICKS(500);	//Set timeout duration to 500ms
	TickType_t xStartTick;

	xStartTick = xTaskGetTickCount();

	/*Wait for cputop fsm switch to WAIT_ON*/
	while (((REG32(PWRCTRL_CPUTOP_FSM_STS0) >> 12) & 0x1F) != PWR_STATE_WAIT_ON) {
		if (xTaskGetTickCount() - xStartTick >= xTimeout) {
			printf("fsm timeout!\n");
			printf(":%x\n", REG32(PWRCTRL_CPUTOP_FSM_STS0));
			printf(":%x\n", REG32(PWRCTRL_CPU0_FSM_STS0));
			printf(":%x\n", REG32(PWRCTRL_CPU1_FSM_STS0));
			printf(":%x\n", REG32(PWRCTRL_CPU2_FSM_STS0));
			printf(":%x\n", REG32(PWRCTRL_CPU3_FSM_STS0));
			vTaskSuspend(NULL);
		}
	}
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
		vIRInit(MODE_HARD_NEC, GPIOD_5, PIN_FUNC1, prvPowerKeyList,
			ARRAY_SIZE(prvPowerKeyList), vIRHandler);
#if BL30_SUSPEND_DEBUG_EN
	else
		printf("skip IR wakeup\n");

	if (IS_EN(BL30_RTC_WAKEUP_MASK)) {
		printf("skip RTC wakeup\n");
		vRtcAlarmClr();
	}
#endif
	vETHInit();

#ifdef CONFIG_CEC_WAKEUP
	vCECInit();
#endif

	vBackupAndClearGpioIrqReg();

#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_SARADC_WAKEUP_MASK))
#endif
		vKeyPadInit();
#if BL30_SUSPEND_DEBUG_EN
	else
		printf("skip SARADC wakeup\n");
#endif

	vGpioIRQInit();

#ifdef CONFIG_HDMIRX_PLUGIN_WAKEUP
	/*ctrl of 5v wake up*/
	if (REG32(TOP_EDID_RAM_OVR0_DATA) & 0x1)
		hdmirx_GpioIRQRegister();
#endif
#if BL30_SUSPEND_DEBUG_EN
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
		vIRDeint();

	vETHDeint();

#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_SARADC_WAKEUP_MASK))
#endif
		vKeyPadDeinit();

#ifdef CONFIG_CEC_WAKEUP
	vCECDeinit();
#endif

#ifdef CONFIG_HDMIRX_PLUGIN_WAKEUP
	/*ctrl of 5v wake up*/
	if (REG32(TOP_EDID_RAM_OVR0_DATA) & 0x1)
		hdmirx_GpioIRQFree();
#endif

	vRestoreGpioIrqReg();

#if BL30_SUSPEND_DEBUG_EN
	exit_func_print();
#endif

#if defined(CONFIG_WATCHDOG)
	vWatchdogDisable();
	vClrWdtFlag();
#endif
}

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
		if (ret < 0) {
			return PWR_ERROR_VDDEE;
		}
		/* set GPIOE_1(VDDCPU_PWM) pinmux to fun1(PWM_B) */
		xPinmuxSet(GPIOE_1, PIN_FUNC1);

		/* enable vddcpu PWM_B_EN */
		REG32(PWM_MISC_REG_B) |= (1 << 0);

		/* open vddcpu PWM B clk_en */
		REG32(CLKCTRL_PWM_CLK_AB_CTRL) |= (1 << 24);

		/***set vdd_cpu val***/
		ret = vPwmMesonsetvoltage(VDDCPU_VOLT, vdd_cpu);
		if (ret < 0) {
			return PWR_ERROR_VDDCPU;
		}

		/***power on vdd_cpu VDDCPU_EN ***/
		ret = xGpioSetDir(GPIOD_14, GPIO_DIR_OUT);
		if (ret < 0) {
			return PWR_ERROR_VDDCPU;
		}

		ret = xGpioSetValue(GPIOD_14, GPIO_LEVEL_HIGH);
		if (ret < 0) {
			return PWR_ERROR_VDDCPU;
		}

		if (shutdown_flag) {
			/***power on WOL&VAD*** vddq power issue*/
/*			ret = xGpioSetDir(GPIOD_4, GPIO_DIR_OUT);
 *			if (ret < 0) {
 *				return PWR_ERROR_WOL_EN;
 *			}
 *
 *			ret = xGpioSetValue(GPIOD_4, GPIO_LEVEL_HIGH);
 *			if (ret < 0) {
 *				return PWR_ERROR_WOL_EN;
 *			}
 */
		}
		/***power on vcc_3v3***/
		ret = xGpioSetDir(GPIOD_10, GPIO_DIR_OUT);
		if (ret < 0) {
			return PWR_ERROR_VCC3V3;
		}

		ret = xGpioSetValue(GPIOD_10, GPIO_LEVEL_HIGH);
		if (ret < 0) {
			return PWR_ERROR_VCC3V3;
		}

		/***power on vcc_5v***/
		ret = xGpioSetDir(GPIO_TEST_N, GPIO_DIR_OUT);
		if (ret < 0) {
			return PWR_ERROR_VCC5V;
		}

		ret = xGpioSetValue(GPIO_TEST_N, GPIO_LEVEL_HIGH);
		if (ret < 0) {
			return PWR_ERROR_VCC5V;
		}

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
		ret = xGpioSetDir(GPIO_TEST_N, GPIO_DIR_OUT);
		if (ret < 0) {
			return PWR_ERROR_VCC5V;
		}

		ret = xGpioSetValue(GPIO_TEST_N, GPIO_LEVEL_LOW);
		if (ret < 0) {
			return PWR_ERROR_VCC5V;
		}

		if (shutdown_flag) {
			/***power off wol &vad*** cause vddq issue*/
/*			ret = xGpioSetDir(GPIOD_4, GPIO_DIR_OUT);
 *			if (ret < 0) {
 *				return PWR_ERROR_WOL_EN;
 *			}
 *
 *			ret = xGpioSetValue(GPIOD_4, GPIO_LEVEL_LOW);
 *			if (ret < 0) {
 *				return PWR_ERROR_WOL_EN;
 *			}
 */
		}
		/***power off vcc_3v3***/
		ret = xGpioSetDir(GPIOD_10, GPIO_DIR_OUT);
		if (ret < 0) {
			return PWR_ERROR_VCC3V3;
		}

		ret = xGpioSetValue(GPIOD_10, GPIO_LEVEL_LOW);
		if (ret < 0) {
			return PWR_ERROR_VCC3V3;
		}

		/***get vdd_cpu val***/
		vdd_cpu = vPwmMesongetvoltage(VDDCPU_VOLT);
		if (vdd_cpu < 0) {
			return PWR_ERROR_VDDCPU;
		}

		/***power off vdd_cpu VDDCPU_EN ***/
		ret = xGpioSetDir(GPIOD_14, GPIO_DIR_OUT);
		if (ret < 0) {
			return PWR_ERROR_VDDCPU;
		}

		ret = xGpioSetValue(GPIOD_14, GPIO_LEVEL_LOW);
		if (ret < 0) {
			return PWR_ERROR_VDDCPU;
		}

		/* set GPIOE_1(VDDCPU_PWM) pinmux to fun(0)gpio */
		xPinmuxSet(GPIOE_1, PIN_FUNC0);

		/***set vddcpu pwm to input***/
		ret = xGpioSetDir(GPIOE_1, GPIO_DIR_IN);
		if (ret < 0) {
			return PWR_ERROR_VDDCPU;
		}

		/*disable vddcpu PWM B clk_en */
		REG32(CLKCTRL_PWM_CLK_AB_CTRL) &= ~(1 << 24);

		/* disable vddcpu PWM_B_EN */
		REG32(PWM_MISC_REG_B) &= ~(1 << 0);

		/***get vdd_ee val***/
		vdd_ee = vPwmMesongetvoltage(VDDEE_VOLT);
		if (vdd_ee < 0) {
			return PWR_ERROR_VDDEE;
		}

		/***set vdd_ee val***/
		ret = vPwmMesonsetvoltage(VDDEE_VOLT, 770);
		if (ret < 0) {
			return PWR_ERROR_VDDEE;
		}

		printf("vddcpu off\n");
		printf("Low power. Wait for wakeup event!\n");
#if BL30_SUSPEND_DEBUG_EN
	} else
		printf("skip power switch\n");
	dump_cpu_fsm_regs();
	show_pwm_regs();
	exit_func_print();
#endif
	return 0;
}

static int platform_power_begin(void)
{
	logi("frz-pwr off\n");
	return 0;
}

static int platform_power_end(void)
{
	logi("frz-pwr on\n");
	return 0;
}

static struct platform_power_ops ops = {
	.begin = platform_power_begin,
	.end = platform_power_end,
};

void platform_power_interface_register(void)
{
	set_platform_power_ops(&ops);
}
