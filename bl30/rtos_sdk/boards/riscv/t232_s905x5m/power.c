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

#include "hdmi_cec.h"
#include "suspend_err.h"

#define VCC5V_GPIO	GPIOC_7
#define VDDCPU_A55_GPIO	GPIO_TEST_N
#define HDMI_PW	GPIOH_6

#define PWR_STATE_WAIT_ON	16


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
			printf("cputop fsm check timed out!\n");
			printf("PWRCTRL_CPUTOP_FSM_STS0: %x\n", REG32(PWRCTRL_CPUTOP_FSM_STS0));
			printf("PWRCTRL_CPU0_FSM_STS0: %x\n", REG32(PWRCTRL_CPU0_FSM_STS0));
			printf("PWRCTRL_CPU1_FSM_STS0: %x\n", REG32(PWRCTRL_CPU1_FSM_STS0));
			printf("PWRCTRL_CPU2_FSM_STS0: %x\n", REG32(PWRCTRL_CPU2_FSM_STS0));
			printf("PWRCTRL_CPU3_FSM_STS0: %x\n", REG32(PWRCTRL_CPU3_FSM_STS0));
			vTaskSuspend(NULL);
		}
	}
}

void str_hw_init(void)
{
	/*enable device & wakeup source interrupt*/
	vIRInit(MODE_HARD_NEC, GPIODV_0, PIN_FUNC1, prvPowerKeyList, ARRAY_SIZE(prvPowerKeyList),
		vIRHandler);
	vETHInit();

#ifdef CONFIG_CEC_WAKEUP
	vCECInit();
#endif

	vBackupAndClearGpioIrqReg();
	vGpioIRQInit();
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

	if (shutdown_flag) {
		/***power on vcc_3.3v***/
		/*
		ret = xGpioSetDir(VCC3V3_GPIO, GPIO_DIR_OUT);
		if (ret < 0) {
			return PWR_ERROR_VCC3V3;
		}

		ret = xGpioSetValue(VCC3V3_GPIO, GPIO_LEVEL_HIGH);
		if (ret < 0) {
			return PWR_ERROR_VCC3V3;
		}
		*/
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

	/***power off hdmi_pw when shutdown***/
	if (shutdown_flag == 1) {
		ret = xGpioSetDir(HDMI_PW, GPIO_DIR_OUT);
		if (ret < 0) {
			return PWR_ERROR_HDMI_PW;
		}

		ret = xGpioSetValue(HDMI_PW, GPIO_LEVEL_LOW);
		if (ret < 0) {
			return PWR_ERROR_HDMI_PW;
		}
	}

	/***power off vcc_5v***/
	ret = xGpioSetDir(VCC5V_GPIO, GPIO_DIR_OUT);
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
	}

	ret = xGpioSetValue(VCC5V_GPIO, GPIO_LEVEL_LOW);
	if (ret < 0) {
		return PWR_ERROR_VCC5V;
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

	printf("Power down\n");
	return 0;
}
