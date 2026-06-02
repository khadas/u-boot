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
#ifdef CONFIG_WATCHDOG
	vSetWdtFlag();
	vWatchdogEnable();
#endif

#ifdef CONFIG_IR
	/*enable device & wakeup source interrupt*/
	vIRInit(MODE_HARD_NEC, GPIOD_2, PIN_FUNC1, prvPowerKeyList, ARRAY_SIZE(prvPowerKeyList),
		vIRHandler);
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

#ifdef CONFIG_KEY
	vKeyPadInit();
#endif
}

void str_hw_disable(void)
{
	/*disable wakeup source interrupt*/
#ifdef CONFIG_IR
	vIRDeint();
#endif

#ifdef CONFIG_ETHERNET
	vETHDeint();
#endif

#ifdef CONFIG_CEC_WAKEUP
	vCECDeinit();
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
}

#define DVB_PWR_EN_GPIO	GPIO_TEST_N
#define VCC5V_GPIO	GPIOD_8
u32 str_power_on(int shutdown_flag)
{
	int ret;

	(void)shutdown_flag;

	/***set vdd_ee val***/
	ret = vPwmMesonsetvoltage(VDDEE_VOLT, vdd_ee);
	if (ret < 0)
		return PWR_ERROR_VDDEE;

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
	return 0;
}

u32 str_power_off(int shutdown_flag)
{
	int ret;

	(void)shutdown_flag;

	/***power off vcc_5v***/
	ret = xGpioSetDir(VCC5V_GPIO, GPIO_DIR_OUT);
	if (ret < 0)
		return PWR_ERROR_VCC5V;

	ret = xGpioSetValue(VCC5V_GPIO, GPIO_LEVEL_LOW);
	if (ret < 0)
		return PWR_ERROR_VCC5V;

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

	printf("Power-down\n");
	return 0;
}
