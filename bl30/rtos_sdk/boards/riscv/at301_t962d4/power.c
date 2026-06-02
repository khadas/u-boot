/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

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
#include "power.h"
#include "stick_mem.h"
#include "hdmirx_wake.h"
#include "hdmi_cec.h"

#define CONFIG_HDMIRX_PLUGIN_WAKEUP
#include "suspend_err.h"

static int vdd_ee;
static int vdd_cpu;

static struct IRPowerKey prvPowerKeyList[] = {
	{ 0xef10fe01, IR_NORMAL }, /* ref tv pwr */
	{ 0xba45bd02, IR_NORMAL }, /* small ir pwr */
	{ 0xef10fb04, IR_NORMAL }, /* old ref tv pwr */
	{ 0xf20dfe01, IR_NORMAL },
	{ 0xe51afb04, IR_NORMAL },
	{ 0xac53fe01, IR_NORMAL },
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

void str_hw_init(void)
{
	/*enable device & wakeup source interrupt*/
	vIRInit(MODE_HARD_NEC, GPIOD_5, PIN_FUNC1, prvPowerKeyList, ARRAY_SIZE(prvPowerKeyList),
		vIRHandler);
	vETHInit();
#ifdef CONFIG_CEC_WAKEUP
	vCECInit();
#endif
	vBackupAndClearGpioIrqReg();
	vGpioIRQInit();
	vKeyPadInit();
#ifdef CONFIG_HDMIRX_PLUGIN_WAKEUP
	/*ctrl of 5v wake up*/
	if (REG32(TOP_EDID_RAM_OVR0_DATA_T5W) & 0x1)
		hdmirx_GpioIRQRegister();
#endif
}

void str_hw_disable(void)
{
	/*disable wakeup source interrupt*/
	vIRDeint();
	vETHDeint();
#ifdef CONFIG_CEC_WAKEUP
	vCECDeinit();
#endif
	vKeyPadDeinit();
	vRestoreGpioIrqReg();
	#ifdef CONFIG_HDMIRX_PLUGIN_WAKEUP
	if (REG32(TOP_EDID_RAM_OVR0_DATA_T5W) & 0x1)
		hdmirx_GpioIRQFree();
	#endif
}

u32 str_power_on(int shutdown_flag)
{
	int ret;

	printf("poweron\n");
	/***set vdd_ee val***/
	ret = vPwmMesonsetvoltage(VDDEE_VOLT, vdd_ee);
	if (ret < 0) {
		return PWR_ERROR_VDDEE;
	}

	/***set vdd_ee val***/
	ret = vPwmMesonsetvoltage(VDDCPU_VOLT, vdd_cpu);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	/***power on vcc3.3***/
	ret = xGpioSetDir(GPIOD_10, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VCC3V3;
	}

	ret = xGpioSetValue(GPIOD_10, GPIO_LEVEL_HIGH);
	if (ret < 0) {
		return PWR_ERROR_VCC3V3;
	}

	if (shutdown_flag) {
		/***power on VDDQ***/
		/* VDDCPU is alway on for 1R47 removed */
		ret = xGpioSetDir(GPIOD_4, GPIO_DIR_OUT);
		if (ret < 0) {
			return PWR_ERROR_VDDQ;
		}

		ret = xGpioSetValue(GPIOD_4, GPIO_LEVEL_HIGH);
		if (ret < 0) {
			return PWR_ERROR_VDDQ;
		}
		/*Wait POWERON_VDDCPU_DELAY for VDDQ stable*/
		vTaskDelay(POWERON_VDDCPU_DELAY);
		printf("poweron VDDQ\n");
	}

	/***power on 5v***/
	REG32(AO_GPIO_TEST_N) = REG32(AO_GPIO_TEST_N) | (1 << 31);

	/*Wait POWERON_VDDIO_DELAY for VDDIO stable*/
	vTaskDelay(POWERON_VDDIO_DELAY);

	return 0;
}

u32 str_power_off(int shutdown_flag)
{
	int ret;

	printf("poweroff 5v\n");
	printf("0x%x\n", REG32(AO_GPIO_TEST_N));

	/*to prevent the leakage on GPIOH_0,8, GPIOZ_0,1,2 */
	xPinmuxSet(GPIOH_0, PIN_FUNC0);
	ret = xGpioSetValue(GPIOH_0, GPIO_LEVEL_LOW);
	ret = xGpioSetDir(GPIOH_0, GPIO_DIR_OUT);
	xPinmuxSet(GPIOH_8, PIN_FUNC0);
	ret = xGpioSetValue(GPIOH_8, GPIO_LEVEL_LOW);
	ret = xGpioSetDir(GPIOH_8, GPIO_DIR_OUT);
	xPinmuxSet(GPIOZ_0, PIN_FUNC0);
	ret = xGpioSetValue(GPIOZ_0, GPIO_LEVEL_LOW);
	ret = xGpioSetDir(GPIOZ_0, GPIO_DIR_OUT);
	xPinmuxSet(GPIOZ_1, PIN_FUNC0);
	ret = xGpioSetValue(GPIOZ_1, GPIO_LEVEL_LOW);
	ret = xGpioSetDir(GPIOZ_1, GPIO_DIR_OUT);
	xPinmuxSet(GPIOZ_2, PIN_FUNC0);
	ret = xGpioSetValue(GPIOZ_2, GPIO_LEVEL_LOW);
	ret = xGpioSetDir(GPIOZ_2, GPIO_DIR_OUT);

	REG32(AO_GPIO_TEST_N) = (REG32(AO_GPIO_TEST_N) << 1) >> 1;

	if (shutdown_flag) {
		/***power off VDDQ***/
		/* VDDCPU is alway on for 1R47 removed */
		ret = xGpioSetDir(GPIOD_4, GPIO_DIR_OUT);
		if (ret < 0) {
			return PWR_ERROR_VDDQ;
		}

		ret = xGpioSetValue(GPIOD_4, GPIO_LEVEL_LOW);
		if (ret < 0) {
			return PWR_ERROR_VDDQ;
		}
		printf("poweroff VDDQ\n");
	}

	/***power off vcc3.3***/
	ret = xGpioSetDir(GPIOD_10, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VCC3V3;
	}

	if (xETHIsExternalPhy()) {
		ret = xGpioSetValue(GPIOD_10, GPIO_LEVEL_LOW);
		if (ret < 0) {
			return PWR_ERROR_VCC3V3;
		}
	}

	/***set vdd_cpu val***/
	vdd_cpu = vPwmMesongetvoltage(VDDCPU_VOLT);
	if (vdd_cpu < 0) {
		return PWR_ERROR_VDDCPU;
	}

	ret = vPwmMesonsetvoltage(VDDCPU_VOLT, 700);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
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

	//REG32( ((0x0000 << 2) + 0xff638c00)) = 0;
	printf("vddcpu off\n");
	printf("Low power. Wait for wakeup event!\n");
	return 0;
}
