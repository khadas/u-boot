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
#include "vad_suspend.h"
#include "power.h"
#include "watchdog.h"
#include "mailbox-api.h"
#include "stick_mem.h"

#include "hdmi_cec.h"
#include "suspend_err.h"

#define VCC5V_GPIO	GPIOC_7
#define VCC3V3_GPIO	GPIOD_10
#define VDDCPU_A55_GPIO	GPIOD_3
#define VDDCPU_A76_GPIO	GPIO_TEST_N

static int vdd_ee;
static int vdddos_npu_vpu;
static int gpu_vol;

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

void str_hw_init(void)
{
#if defined(CONFIG_WATCHDOG)
	vSetWdtFlag();
	vWatchdogEnable();
#endif

	/*enable device & wakeup source interrupt*/
	vIRInit(MODE_HARD_NEC, GPIOD_5, PIN_FUNC1, prvPowerKeyList, ARRAY_SIZE(prvPowerKeyList),
		vIRHandler);
#ifdef CONFIG_CEC_WAKEUP
	vCECInit();
#endif
	vBackupAndClearGpioIrqReg();
	vGpioIRQInit();
	vETHInit();
	vKeyPadInit();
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

#if defined(CONFIG_WATCHDOG)
	vWatchdogDisable();
	vClrWdtFlag();
#endif
}

u32 str_power_on(int shutdown_flag)
{
	int ret;

	(void)shutdown_flag;

	/***power on A55 vdd_cpu***/
	ret = xGpioSetDir(VDDCPU_A55_GPIO, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	ret = xGpioSetValue(VDDCPU_A55_GPIO, GPIO_LEVEL_HIGH);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	/***power on A76 vdd_cpu***/
	ret = xGpioSetDir(VDDCPU_A76_GPIO, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	ret = xGpioSetValue(VDDCPU_A76_GPIO, GPIO_LEVEL_HIGH);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	/***set dos/npu/vpu val***/
	if (vdddos_npu_vpu) {
		ret = vPwmMesonsetvoltage(VDDDOS_NPU_VPU, vdddos_npu_vpu);
		if (ret < 0) {
			return PWR_ERROR_VDDDOS;
		}
	}

	/* Restore gpu's voltage */
	if (gpu_vol) {
		ret = vPwmMesonsetvoltage(GPU_VOLT, gpu_vol);
		if (ret < 0) {
			return PWR_ERROR_VDDGPU;
		}
	}

	/***set vdd_ee val***/
	ret = vPwmMesonsetvoltage(VDDEE_VOLT, vdd_ee);
	if (ret < 0) {
		return PWR_ERROR_VDDEE;
	}

	/***power on vcc_3.3v***/
	ret = xGpioSetDir(VCC3V3_GPIO, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VCC3V3;
	}

	ret = xGpioSetValue(VCC3V3_GPIO, GPIO_LEVEL_HIGH);
	if (ret < 0) {
		return PWR_ERROR_VCC3V3;
	}

	/***power on vcc_5v***/
	ret = xGpioSetDir(VCC5V_GPIO, GPIO_DIR_IN);
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
	}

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
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
	}

	ret = xGpioSetValue(VCC5V_GPIO, GPIO_LEVEL_LOW);
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
	}

	/***power off vcc_3.3v***/
	ret = xGpioSetDir(VCC3V3_GPIO, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VCC3V3;
	}

	ret = xGpioSetValue(VCC3V3_GPIO, GPIO_LEVEL_LOW);
	if (ret < 0) {
		return PWR_ERROR_VCC3V3;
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

	/*** set dos/npu/vpu power***/
	vdddos_npu_vpu = vPwmMesongetvoltage(VDDDOS_NPU_VPU);
	if (vdddos_npu_vpu < 0) {
		vdddos_npu_vpu = 0;
	} else {
		ret = vPwmMesonsetvoltage(VDDDOS_NPU_VPU, 770);
		if (ret < 0)
			return PWR_ERROR_VDDDOS;
	}

	gpu_vol = vPwmMesongetvoltage(GPU_VOLT);
	if (gpu_vol < 0) {
		gpu_vol = 0;
	} else {
		ret = vPwmMesonsetvoltage(GPU_VOLT, 800);
		if (ret < 0)
			return PWR_ERROR_VDDGPU;
	}

	/***power off A55 vdd_cpu***/
	ret = xGpioSetDir(VDDCPU_A55_GPIO, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	ret = xGpioSetValue(VDDCPU_A55_GPIO, GPIO_LEVEL_LOW);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	/***power off A76 vdd_cpu***/
	ret = xGpioSetDir(VDDCPU_A76_GPIO, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	ret = xGpioSetValue(VDDCPU_A76_GPIO, GPIO_LEVEL_LOW);
	if (ret < 0) {
		return PWR_ERROR_VDDCPU;
	}

	printf("Power down\n");
	return 0;
}
