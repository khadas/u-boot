/*
 * Copyright (c) 2025-2026 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <string.h>

#include "FreeRTOS.h"
#include "suspend.h"
#include "task.h"
#include "gpio.h"

#include "queue.h"    /* RTOS queue related API prototypes. */
#include "timers.h"   /* Software timer related API prototypes. */
#include "semphr.h"   /* Semaphore related API prototypes. */

#include "timer_source.h"
#include "mailbox-api.h"
#include "stick_mem.h"
#include "bt_clock_sync.h"

#define MBTAG "BT_CLOCK_SYNC"
#define PRINT(...) printf(__VA_ARGS__)
#ifndef BT_CLOCK_SYNC_HOST
#define BT_CLOCK_SYNC_HOST GPIOX_9 //Different boards require compatibility. For ba402 is GPIOX_9
#endif

#define AO2ARM_INTERVAL (500)	// ms
#define CMD_OPEN_TS     1
#define CMD_CLOSE_TS    2
#define MBOX_MSG_LEN    8


static TaskHandle_t AoSendBtClockHandler;
static struct xClientMboxChan *pxAO2ARMDevChan;
static uint64_t bt_clock_sync_times;

static void vBTClockSyncIsr(void)
{
	BaseType_t xYieldRequired = pdFALSE;

	bt_clock_sync_times = timere_read_us();

	vTaskNotifyGiveFromISR(AoSendBtClockHandler, &xYieldRequired);
};

static void vAoSendBtClockTask(void *pvParameters)
{
	struct xMboxData xMboxData;
	char cSendMsg[MBOX_MSG_LEN] = {0};
	uint64_t *ts = (uint64_t *)cSendMsg;

	(void)pvParameters;

	xMboxData.ulCmd = MBX_CMD_SEND_AO2AP_CLOCK_SYNC;
	xMboxData.pvTxbuf = cSendMsg;
	xMboxData.pvRxbuf = NULL;
	xMboxData.ucTxSize = sizeof(cSendMsg);
	xMboxData.ucRxSize = 0;

	while (1) {
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
		ts[0] = bt_clock_sync_times;
		xMboxSendMsg(pxAO2ARMDevChan, &xMboxData);
		//vTaskDelay(pdMS_TO_TICKS(AO2ARM_INTERVAL));
	}
}

#ifdef RECEIVE_CMD
static void xMboxGetClockSyncParam(void *msg)
{
	int ret;
	char *pdata = msg;

	if (!pdata)
		return;

	if (*pdata == CMD_OPEN_TS) {
		xPinmuxSet(BT_CLOCK_SYNC_HOST, PIN_FUNC0);
		xGpioSetDir(BT_CLOCK_SYNC_HOST, GPIO_DIR_IN);
		xPinconfSet(BT_CLOCK_SYNC_HOST, PINF_CONFIG_BIAS_PULL_UP);
		ret = xRequestGpioIRQ(BT_CLOCK_SYNC_HOST, vBTClockSyncIsr, IRQF_TRIGGER_FALLING);
		if (ret) {
			PRINT("[%s] request gpio irq failed retrying...\n", MBTAG);
			ret = xRequestGpioIRQ(BT_CLOCK_SYNC_HOST,
					vBTClockSyncIsr, IRQF_TRIGGER_FALLING);
			if (ret)
				PRINT("[%s] retry request gpio irq failed\n", MBTAG);
		}
		PRINT("[%s] BT clock sync open ts\n", MBTAG);
	} else if (*pdata == CMD_CLOSE_TS) {
		vFreeGpioIRQ(BT_CLOCK_SYNC_HOST);
		PRINT("[%s] BT clock sync close ts\n", MBTAG);
	} else {
		PRINT("[%s] BT clock sync unknown cmd: %d\n", MBTAG, *pdata);
	}
}
#endif

static int vRegisterBtClockSyncCallBack(void)
{
	int ret = 0;

#ifdef RECEIVE_CMD
	ret = xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL, MBX_CMD_GET_CLOCK_SYNC_PARAM,
						    (void *)xMboxGetClockSyncParam, 1);
	if (ret)
		return ERR_MBOX(ENOSPC);
#endif
	return ret;
}

int bt_clock_sync_init(void)
{
	int ret;

	PRINT("[%s] init\n", MBTAG);
	bt_clock_sync_times = 0;

	xPinmuxSet(BT_CLOCK_SYNC_HOST, PIN_FUNC0);
	xGpioSetDir(BT_CLOCK_SYNC_HOST, GPIO_DIR_IN);
	xPinconfSet(BT_CLOCK_SYNC_HOST, PINF_CONFIG_BIAS_PULL_UP);
	ret = xRequestGpioIRQ(BT_CLOCK_SYNC_HOST, vBTClockSyncIsr, IRQF_TRIGGER_FALLING);
	if (ret)
		PRINT("[%s] request gpio irq failed\n", MBTAG);

	pxAO2ARMDevChan = xMboxRequestChan(AO2REE_CLK_SYNC);
	if (!pxAO2ARMDevChan)
		PRINT("[%s] pxAO2ARMDevChan request fail!\n", MBTAG);

	ret = vRegisterBtClockSyncCallBack();

	if (pxAO2ARMDevChan) {
		xTaskCreate(vAoSendBtClockTask, "AOSendBtClockTask", configMINIMAL_STACK_SIZE,
				0, TASK_PRIORITY, (TaskHandle_t *)&AoSendBtClockHandler);
	}

	return ret;
}

int bt_clock_sync_deinit(void)
{
	vFreeGpioIRQ(BT_CLOCK_SYNC_HOST);

	if (AoSendBtClockHandler != NULL) {
		vTaskDelete(AoSendBtClockHandler);
		AoSendBtClockHandler = NULL;
	}

	if (pxAO2ARMDevChan) {
		xMboxFreeChan(pxAO2ARMDevChan);
		pxAO2ARMDevChan = NULL;
	}

	return 0;
}

