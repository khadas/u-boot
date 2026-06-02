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
#include "hdmi_cec.h"
#include "power.h"
#include "suspend_err.h"

static int vdd_ee;

static struct IRPowerKey prvPowerKeyList[] = {
	{ 0xef10fe01, IR_NORMAL }, /* ref tv pwr */
	{ 0xba45bd02, IR_NORMAL }, /* small ir pwr */
	{ 0xef10fb04, IR_NORMAL }, /* old ref tv pwr */
	{ 0xf20dfe01, IR_NORMAL },
	{ 0xe51afb04, IR_NORMAL },
	{ 0xff00fe06, IR_NORMAL },
	{ 0x3ac5bd02, IR_CUSTOM },
	{}
	/* add more */
};

static void vIRHandler(struct IRPowerKey *pkey)
{
	uint32_t buf[4] = { 0 };

	if (pkey->type == IR_NORMAL)
		buf[0] = REMOTE_WAKEUP;
	else if (pkey->type == IR_CUSTOM)
		buf[0] = REMOTE_CUS_WAKEUP;

	/* do sth below  to wakeup*/
	STR_Wakeup_src_Queue_Send_FromISR(buf);
};

void str_hw_init(void)
{
	/*enable device & wakeup source interrupt*/
	vIRInit(MODE_HARD_NEC, GPIOAO_6, PIN_FUNC1, prvPowerKeyList, ARRAY_SIZE(prvPowerKeyList),
		vIRHandler);
	vETHInit();
#ifdef CONFIG_CEC_WAKEUP
	vCECInit();
#endif
	vBackupAndClearGpioIrqReg();
	vGpioIRQInit();
	vKeyPadInit();
	//Bt_GpioIRQRegister();
}

void str_hw_disable(void)
{
	/*disable wakeup source interrupt*/
	vIRDeint();
	vETHDeint();
#ifdef CONFIG_CEC_WAKEUP
	vCECDeinit();
#endif
	//Bt_GpioIRQFree();
	vKeyPadDeinit();
	vRestoreGpioIrqReg();
}

u32 str_power_on(int shutdown_flag)
{
	int ret;

	/***set vdd_ee val***/
	ret = vPwmMesonsetvoltage(VDDEE_VOLT, vdd_ee);
	if (ret < 0) {
		return PWR_ERROR_VDDEE;
	}

	/***power on vcc3.3/VDDCPU***/
	ret = xGpioSetDir(GPIOAO_2, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	ret = xGpioSetValue(GPIOAO_2, GPIO_LEVEL_HIGH);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	if (shutdown_flag) {
		/***power on VDDQ***/
		REG32(AO_GPIO_TEST_N) = REG32(AO_GPIO_TEST_N) | (1 << 31);
		/*Wait POWERON_VDDCPU_DELAY for VDDCPU stable*/
		vTaskDelay(POWERON_VDDCPU_DELAY);
	}

	/***power on 5v***/
	ret = xGpioSetDir(GPIOAO_10, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
	}

	ret = xGpioSetValue(GPIOAO_10, GPIO_LEVEL_HIGH);
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
	}

	/*Wait POWERON_VDDIO_DELAY for VDDIO stable*/
	vTaskDelay(POWERON_VDDIO_DELAY);
	return 0;
}

u32 str_power_off(int shutdown_flag)
{
	int ret;

	printf("poweroff 5v\n");
	ret = xGpioSetDir(GPIOAO_10, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
	}

	ret = xGpioSetValue(GPIOAO_10, GPIO_LEVEL_LOW);
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
	}

	printf("0x%x\n", REG32(AO_GPIO_TEST_N));

	if (shutdown_flag) {
		/***power off VDDQ***/
		REG32(AO_GPIO_TEST_N) = (REG32(AO_GPIO_TEST_N) << 1) >> 1;
	}

	/***power off vcc3.3/VDDCPU***/
	ret = xGpioSetDir(GPIOAO_2, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	ret = xGpioSetValue(GPIOAO_2, GPIO_LEVEL_LOW);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	/***set vdd_ee val***/
	vdd_ee = vPwmMesongetvoltage(VDDEE_VOLT);
	if (vdd_ee < 0) {
		return PWR_ERROR_VDDEE;
	}

	ret = vPwmMesonsetvoltage(VDDEE_VOLT, 860);
	if (ret < 0) {
		return PWR_ERROR_VDDEE;
	}
	printf("vddcpu off\n");
	printf("Low power. Wait for wakeup event!\n");
	//REG32( ((0x0000 << 2) + 0xff638c00)) = 0;
	return 0;
}
