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
#include "vad_suspend.h"
#include "wakeup.h"
#include "power.h"
#include "watchdog.h"
#include "mailbox-api.h"
#include "rtc.h"
#include "meson_i2c_slave.h"
#include "suspend_err.h"
#include "stick_mem.h"

/*#define SHOW_LATENCY */

/*#define ENABLE_KEYPAD */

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
#ifdef SHOW_LATENCY
uint32_t start_suspend_time;
uint32_t end_suspend_time;
uint32_t start_resume_time;
uint32_t end_resume_time;
#endif

static void vIRHandler(struct IRPowerKey *pkey)
{
	uint32_t buf[4] = { 0 };

	if (pkey->type == IR_NORMAL)
		buf[0] = REMOTE_WAKEUP;
	else if (pkey->type == IR_CUSTOM)
		buf[0] = REMOTE_CUS_WAKEUP;

#ifdef SHOW_LATENCY
	start_resume_time = timere_read_us();
#endif
	stick_mem_write(STICK_IR_WAKEUP_KEY, pkey->code);
	STR_Wakeup_src_Queue_Send_FromISR(buf);
};

void str_hw_init(void)
{
#if defined(CONFIG_WATCHDOG)
	vSetWdtFlag();
	vWatchdogEnable();
#endif

#ifdef SHOW_LATENCY
	start_suspend_time = timere_read_us();
#endif
	/*enable device & wakeup source interrupt*/
	vIRInit(MODE_HARD_NEC, GPIOAO_1, PIN_FUNC3, prvPowerKeyList, ARRAY_SIZE(prvPowerKeyList),
		vIRHandler);
	vETHInit();

	vBackupAndClearGpioIrqReg();
	vGpioIRQInit();
#if defined(ENABLE_KEYPAD)
	vKeyPadInit();
#endif
	vRtcEnableIrq();
}

void str_hw_disable(void)
{
	/*disable wakeup source interrupt*/
	vIRDeint();
	vETHDeint();
#if defined(ENABLE_KEYPAD)
	vKeyPadDeinit();
#endif
	vRestoreGpioIrqReg();
	vRtcDisableIrq();

#if defined(CONFIG_WATCHDOG)
	vWatchdogDisable();
	vClrWdtFlag();
#endif
}

u32 str_power_on(int shutdown_flag)
{
	int ret;

	(void)shutdown_flag;

	/* open PWM clk */
	REG32(CLKCTRL_PWM_CLK_EF_CTRL) |= (1 << 24) | (1 << 8);

	/* set GPIOE_1 pinmux to pwm */
	xPinmuxSet(GPIOE_1, PIN_FUNC1);

	/* enable vddcpu PWM channel */
	REG32(PWMEF_MISC_REG_AB) |= (1 << 1);

	/***set vdd_cpu val***/
	ret = vPwmMesonsetvoltage(VDDCPU_VOLT, vdd_cpu);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	/***power on vdd_cpu***/
	ret = xGpioSetDir(GPIO_TEST_N, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	ret = xGpioSetValue(GPIO_TEST_N, GPIO_LEVEL_HIGH);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	/***set vdd_ee val***/
	ret = vPwmMesonsetvoltage(VDDEE_VOLT, vdd_ee);
	if (ret < 0) {
		return PWR_ERROR_VDDEE;
	}

	if (shutdown_flag) {
		/***power on DDR_EN***/
		ret = xGpioSetDir(GPIOAO_0, GPIO_DIR_OUT);
		if (ret < 0) {
			return PWR_ERROR_DDR_EN;
		}

		ret = xGpioSetValue(GPIOAO_0, GPIO_LEVEL_HIGH);
		if (ret < 0) {
			return PWR_ERROR_DDR_EN;
		}
#ifdef CONFIG_UART_WAKEUP
		vUartWakeupDeint(NULL);
#endif
	}

	/***power on vcc_5v***/
	ret = xGpioSetDir(GPIOAO_5, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
	}

	ret = xGpioSetValue(GPIOAO_5, GPIO_LEVEL_HIGH);
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
	}

	/*HW need POWERON_VDDCPU_DELAY for VDDCPU stable, So SW add margin to 10ms*/
	vTaskDelay(POWERON_VDDCPU_DELAY);

	printf("vddcpu on\n");
#ifdef SHOW_LATENCY
	end_resume_time = timere_read_us();
	printf("BL30 su TS: %d TE: %d\n", start_suspend_time, end_suspend_time);
	printf("BL30 re TS: %d TE: %d\n", start_resume_time, end_resume_time);
#endif
	/* this reset must excute immediately after power on because the wrapper is reseted*/
	if (shutdown_flag)
		watchdog_reset_system();
	return 0;
}

u32 str_power_off(int shutdown_flag)
{
	int ret;

	(void)shutdown_flag;

	/***power off vcc_5v***/
	ret = xGpioSetDir(GPIOAO_5, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
	}

	ret = xGpioSetValue(GPIOAO_5, GPIO_LEVEL_LOW);
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
	}

	if (shutdown_flag) {
		/***power off DDR_EN***/
		ret = xGpioSetDir(GPIOAO_0, GPIO_DIR_OUT);
		if (ret < 0) {
			return PWR_ERROR_DDR_EN;
		}
		/***for rtc only power save***/
		ret = xPinconfSet(GPIOAO_0, PINF_CONFIG_BIAS_DISABLE);
		if (ret < 0) {
			return PWR_ERROR_DDR_EN;
		}

		ret = xGpioSetValue(GPIOAO_0, GPIO_LEVEL_LOW);
		if (ret < 0) {
			return PWR_ERROR_DDR_EN;
		}

		/***for rtc only power save***/
		ret = xPinconfSet(GPIOAO_4, PINF_CONFIG_BIAS_DISABLE);
		if (ret < 0) {
			return PWR_ERROR_DDR_EN;
		}
	}

	/***set vdd_ee val***/
	vdd_ee = vPwmMesongetvoltage(VDDEE_VOLT);
	if (vdd_ee < 0) {
		return PWR_ERROR_VDDEE;
	}

	ret = vPwmMesonsetvoltage(VDDEE_VOLT, 770);
	if (ret < 0) {
		return PWR_ERROR_VDDEE;
	}

	/***set vdd_cpu val***/
	vdd_cpu = vPwmMesongetvoltage(VDDCPU_VOLT);
	if (vdd_cpu < 0)
		return PWR_ERROR_VDDCPU;

	/***power off vdd_cpu***/
	ret = xGpioSetDir(GPIO_TEST_N, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	/***for rtc only power save***/
	ret = xPinconfSet(GPIO_TEST_N, PINF_CONFIG_BIAS_DISABLE);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	ret = xGpioSetValue(GPIO_TEST_N, GPIO_LEVEL_LOW);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	/* set GPIOE_1 pinmux to gpio */
	xPinmuxSet(GPIOE_1, PIN_FUNC0);

	/***set vddcpu pwm to input***/
	ret = xGpioSetDir(GPIOE_1, GPIO_DIR_IN);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	/*disable PWM CLK*/
	REG32(CLKCTRL_PWM_CLK_EF_CTRL) &= ~(1 << 24);

	/* disable PWM channel */
	REG32(PWMEF_MISC_REG_AB) &= ~(1 << 1);

	if (shutdown_flag) {
		vIRDeint();
		vIRInit(MODE_HARD_NEC_32K, GPIOAO_1, PIN_FUNC3, prvPowerKeyList,
			ARRAY_SIZE(prvPowerKeyList), vIRHandler);
		vIR32KInit(prvPowerKeyList[0].code, 0x00);
#ifdef CONFIG_UART_WAKEUP
		vUartWakeupInit(GPIOAO_1, GPIOAO_0, PIN_FUNC2, 1,
				NULL, 600, 32000);
#endif
		/* set GPIOAO_2/3 pinmux to i2c slave */
		// xPinmuxSet(GPIOAO_2, PIN_FUNC2);
		// xPinmuxSet(GPIOAO_3, PIN_FUNC2);
		// xI2cSlaveMesonInit(0, 0);
	}

	printf("vddcpu off\n");

#ifdef SHOW_LATENCY
	end_suspend_time = timere_read_us();
#endif
	return 0;
}
