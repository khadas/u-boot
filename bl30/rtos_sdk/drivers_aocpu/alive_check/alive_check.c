/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <stdbool.h>
#include "FreeRTOS.h"
#include "uart.h"
#include "common.h"
#include "mailbox-api.h"
#include "timers.h"
#include "stick_mem.h"
#include "alive_check.h"
#include "timer_source.h"
#include "watchdog_dump.h"
#include "gcc_compiler_attributes.h"

#define ARM_ALIVE_CHECK_TIMEOUT (10000) //ms
#define ARM_ALIVE_CHECK_START_DEFAULT (0)
#define ARM_ALIVE_CHECK_DIS 0x7500
#define ARM_ALIVE_CHECK_EN 0x7501
#define ARM_ALIVE_CHECK_ONOFF 0x7502
#define ARM_ALIVE_CHECK_TIMESET 0x7503
#define ARM_ALIVE_CHECK_MSG 0x7504
#define ARM_ALIVE_CHECK_DUMP 0x7505
#define ARM_ALIVE_CHECK_TIMEOUT_VAL_S_MAX	\
	((uint32_t)((uint64_t)((TickType_t)~(TickType_t)0) * 1000 / configTICK_RATE_HZ / 1000))

static TimerHandle_t xARMAliveCheckTimer;
static uint8_t arm_alive_check_en;
static uint32_t arm_alive_check_timeout;
static bool cpu_stuck;

__weak void vARMAliveCheckDump(void)
{
}

static void vARMAliveCheckHandler(TimerHandle_t xTimer)
{
	(void)xTimer;

	taskENTER_CRITICAL();

	printf("\nno ARM A_c msg for %ds\n",
		cpu_stuck ? arm_alive_check_timeout / 4 : arm_alive_check_timeout);

	vARMAliveCheckDump();

	if (!cpu_stuck) {
		xTimerChangePeriod(xARMAliveCheckTimer,
			   pdMS_TO_TICKS((uint64_t)arm_alive_check_timeout * 250),
			   0);
		cpu_stuck = true;
	}

	taskEXIT_CRITICAL();
}

void vARMAliveCheckStart(void)
{
	if (xARMAliveCheckTimer && !arm_alive_check_en)
		xTimerStart(xARMAliveCheckTimer, 0);
}

void vARMAliveCheckStop(void)
{
	if (xARMAliveCheckTimer && arm_alive_check_en)
		xTimerStop(xARMAliveCheckTimer, 0);
}

void vARMAliveCheckReset(void)
{
	if (xARMAliveCheckTimer && arm_alive_check_en)
		xTimerReset(xARMAliveCheckTimer, 0);
}

static void *xARMAliveCheckCallback(void *msg)
{
	uint32_t check_data = *(uint32_t *)msg;
	uint32_t timeout_val_s;
	uint8_t ret = 0;

	switch (check_data) {
	case ARM_ALIVE_CHECK_DIS:
		/* Disable ARM alive check */
		if (arm_alive_check_en) {
			vARMAliveCheckStop();
			arm_alive_check_en = 0;
		}

		printf("ARM A_c dis\n");
		break;
	case ARM_ALIVE_CHECK_EN:
		/* Enable arm alive check */
		if (!arm_alive_check_en) {
			vARMAliveCheckStart();
			arm_alive_check_en = 1;
		}

		printf("ARM A_c en\n");
		break;
	case ARM_ALIVE_CHECK_ONOFF:
		if (arm_alive_check_en)
			printf("ARM A_c: ON\n");
		else
			printf("ARM A_c: OFF\n");

		*(uint32_t *)msg = arm_alive_check_en;
		ret = 1;
		break;
	case ARM_ALIVE_CHECK_TIMESET:
		timeout_val_s = *((uint32_t *)msg + 1);
		if (timeout_val_s > ARM_ALIVE_CHECK_TIMEOUT_VAL_S_MAX) {
			//printf("ARM A_c %us exceeds max\n", timeout_val_s);
			timeout_val_s = ARM_ALIVE_CHECK_TIMEOUT_VAL_S_MAX;
		}

		printf("ARM A_c: set timeout %us\n", timeout_val_s);
		arm_alive_check_timeout = timeout_val_s;
		xTimerChangePeriod(xARMAliveCheckTimer,
				   pdMS_TO_TICKS((uint64_t)timeout_val_s * 1000),
				   0);
//		xTimerStop(xARMAliveCheckTimer, 0);
		break;
	case ARM_ALIVE_CHECK_MSG:
		if (arm_alive_check_en) {
//			printf("Receive ARM A_c msg, send ack\n");
			vARMAliveCheckReset();
		}

		break;
	case ARM_ALIVE_CHECK_DUMP:
		vARMAliveCheckDump();
		break;
	default:
		printf("ARM A_c: unknown data\n");
		break;
	}

	if (ret == 0)
		*(uint32_t *)msg = 1;

	return NULL;
}

void vARMAliveCheckInit(void)
{
	xARMAliveCheckTimer = xTimerCreate((const char *)"ARMAcTimer",
					   pdMS_TO_TICKS(ARM_ALIVE_CHECK_TIMEOUT),
					   pdTRUE,
					   NULL,
					   vARMAliveCheckHandler);
	if (!xARMAliveCheckTimer) {
		printf("Cr ARM A_c timer failed!\n");
		return;
	}

	arm_alive_check_timeout = ARM_ALIVE_CHECK_TIMEOUT / 1000;
#if ARM_ALIVE_CHECK_START_DEFAULT
	printf("Start ARM A_c by default\n");
	vARMAliveCheckStart();
	arm_alive_check_en = 1;
#endif

	xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL,
					      MBX_CMD_ARM_ALIVE_CHECK,
					      xARMAliveCheckCallback,
					      1);
}
