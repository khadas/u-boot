/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "FreeRTOS.h"
#include "common.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <semphr.h>
#include <task.h>
#include "keypad.h"
#include "saradc.h"

struct xOneAdcKeyInfo {
	enum KeyState keyState;
	uint16_t jitterCount;
	uint16_t keepCount;
	bool ignoreEvent;
	struct xAdcKeyInfo *adcKeyInfo;
	struct xOneAdcKeyInfo *xNext;
};

static struct xOneAdcKeyInfo *xHeadKey;
static TaskHandle_t xAdcKeyTaskHandle;
static TaskHandle_t xWaitTaskHandle;
static bool broke;

/* short press: 40ms */
static uint16_t shortPressCycle = (40 / TIMER_CYCLE_TIME);
/* long press: 8000ms */
static uint16_t longPressCycle = (8000 / TIMER_CYCLE_TIME);

static void prReportEvent(struct xAdcKeyInfo *xKey, uint32_t event)
{
	struct xReportEvent reportEvent;

	reportEvent.ulCode = xKey->keyInitInfo.ulKeyId;
	reportEvent.data = xKey->keyInitInfo.data;
	reportEvent.event = event;
	reportEvent.responseTime = 0;

	if (xKey->keyInitInfo.CallBack)
		xKey->keyInitInfo.CallBack(reportEvent);
}

static void prAdcKeyProcess(void)
{
	int ret;
	uint16_t usAdcData, max, min;
	struct xOneAdcKeyInfo *xPassBtn = xHeadKey;
	struct xAdcKeyInfo *adcKeyInfo;

	for (xPassBtn = xHeadKey; xPassBtn != NULL; xPassBtn = xPassBtn->xNext) {
		if (broke)
			return;

		adcKeyInfo = xPassBtn->adcKeyInfo;
		ret = xAdcGetSample(&usAdcData, 1, &(adcKeyInfo->xAdcDecp));
		if (ret < 0)
			continue;
		max = adcKeyInfo->ulValue + SAMPLE_DEVIATION;
		min = adcKeyInfo->ulValue > SAMPLE_DEVIATION ?
		      adcKeyInfo->ulValue - SAMPLE_DEVIATION : 0;
		if (xPassBtn->keyState == UP) {
			/*
			 * The pressing time exceeds the jitter time,
			 * indicating that the pressing is effective.
			 */
			if (usAdcData >= min && usAdcData <= max) {
				if (xPassBtn->jitterCount < KEY_JITTER_COUNT) {
					xPassBtn->jitterCount++;
					return;
				}
				xPassBtn->keepCount = xPassBtn->jitterCount;
				xPassBtn->keyState = DOWN;
			}
			/* Reset jitter count */
			xPassBtn->jitterCount = 0;
		} else if (xPassBtn->keyState == DOWN) {
			/*
			 * Short press and then release, we will report
			 * the short press event after the jitter time has elapsed.
			 */
			if (usAdcData < min || usAdcData > max) {
				if (xPassBtn->jitterCount < KEY_JITTER_COUNT) {
					xPassBtn->jitterCount++;
					return;
				}
				if ((xPassBtn->keepCount >= shortPressCycle) &&
				    xPassBtn->ignoreEvent == false)
					prReportEvent(adcKeyInfo, EVENT_SHORT);
				xPassBtn->jitterCount = 0;
				xPassBtn->keyState = UP;
				xPassBtn->ignoreEvent = false;
			} else {
				xPassBtn->jitterCount = 0;
				/* We keep counting for the duration of the press */
				if (xPassBtn->keepCount < longPressCycle)
					xPassBtn->keepCount++;
				if (xPassBtn->ignoreEvent)
					continue;
				/*
				 * After reaching the maximum time, we directly
				 * report the event and ignore subsequent events
				 * that occur when the button is released or continuously pressed.
				 */
				if (adcKeyInfo->keyInitInfo.eventMask & EVENT_LONG) {
					if (xPassBtn->keepCount >= longPressCycle) {
						xPassBtn->keyState = UP;
						prReportEvent(adcKeyInfo, EVENT_LONG);
						xPassBtn->ignoreEvent = true;
					}
				}
			}
		}
	}
}

static void prvAddAdcKey(struct xOneAdcKeyInfo *xKey)
{
	if (!xKey)
		return;
	xKey->xNext = xHeadKey;
	xHeadKey = xKey;
}

void vCreateAdcKey(struct xAdcKeyInfo *keyArr, uint16_t keyNum)
{
	uint16_t i;
	struct xOneAdcKeyInfo *xOneKey;
	struct xKeyInitInfo *keyInitInfo;
	struct xAdcKeyInfo *adcKeyInfo;

	for (i = 0; i < keyNum; i++) {
		keyInitInfo = &(keyArr[i].keyInitInfo);

		if (keyInitInfo->ulKeyId < ADCKEY_ID_BASE) {
			printf("ADCKEY: %d < 512 FAIL\n", i);
			continue;
		}

		xOneKey = pvPortMalloc(sizeof(struct xOneAdcKeyInfo));
		if (xOneKey == NULL)
			goto fail_alloc2;

		adcKeyInfo = pvPortMalloc(sizeof(struct xAdcKeyInfo));
		if (adcKeyInfo == NULL)
			goto fail_alloc1;

		memcpy(adcKeyInfo, &keyArr[i], sizeof(struct xAdcKeyInfo));
		memset(xOneKey, 0, sizeof(struct xOneAdcKeyInfo));
		/*
		 * Here, it is assumed that the key is pressed, so that the first
		 * release event can be ignored, which is used to solve the problem
		 * that the kernel is awakened immediately after long pressing
		 * to enter STR.
		 */
		xOneKey->ignoreEvent = true;
		xOneKey->keyState = DOWN;
		xOneKey->adcKeyInfo = adcKeyInfo;
		prvAddAdcKey(xOneKey);

		printf("ADCKEY: SETUP %d\n", keyInitInfo->ulKeyId);
	}

	return;

fail_alloc1:
	vPortFree(xOneKey);
fail_alloc2:
	printf("ADCKEY: NOMEM %d\n", i);
}

void vAdcKeySetShortPressCycle(uint16_t cycle)
{
	shortPressCycle = cycle;
}

void vAdcKeySetLongPressCycle(uint16_t cycle)
{
	longPressCycle = cycle;
}

void vDestroyAdcKey(void)
{
	struct xOneAdcKeyInfo *xPassBtn, *xTmpBtn;
	uint32_t key_id;

	for (xPassBtn = xHeadKey; xPassBtn != NULL;) {
		key_id = xPassBtn->adcKeyInfo->keyInitInfo.ulKeyId;

		vPortFree(xPassBtn->adcKeyInfo);

		xTmpBtn = xPassBtn;
		xPassBtn = xPassBtn->xNext;

		vPortFree(xTmpBtn);

		printf("ADCKEY: REMOVE %d\n", key_id);
	}

	xHeadKey = NULL;
}

static void prAdcKeyReset(void)
{
	struct xOneAdcKeyInfo *xPassBtn = xHeadKey;

	for (xPassBtn = xHeadKey; xPassBtn; xPassBtn = xPassBtn->xNext) {
		xPassBtn->ignoreEvent = true;
		xPassBtn->keyState = DOWN;
		xPassBtn->jitterCount = 0;
		xPassBtn->keepCount = 0;
	}
}

static void prAdcKeyProcessTask(void *pvParameters)
{
	(void)pvParameters;

	prAdcKeyReset();

	while (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(TIMER_CYCLE_TIME)) != pdTRUE)
		prAdcKeyProcess();

	/* Notify the waiting task that processing has been completed. */
	xTaskNotifyGive(xWaitTaskHandle);

	vTaskDelete(NULL);
}

void vAdcKeyEnable(void)
{
	vAdcInit();
	vAdcHwEnable();

	broke = false;
	xTaskCreate(prAdcKeyProcessTask, "ADCKEY_TASK", configMINIMAL_STACK_SIZE,
		    NULL, tskIDLE_PRIORITY + 1, &xAdcKeyTaskHandle);
	configASSERT(xAdcKeyTaskHandle);
}

void vAdcKeyDisable(void)
{
	xWaitTaskHandle = xTaskGetCurrentTaskHandle();

	/* Notify task to exit. */
	xTaskNotifyGive(xAdcKeyTaskHandle);
	broke = true;
	vAdcBreakSample();

	/* Awaiting task exit. */
	if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(500)) != pdTRUE)
		printf("ADCKEY: DEL TASK FAIL\n");

	vAdcHwDisable();
	vAdcDeinit();
}

int vAdcKeyIsEmpty(void)
{
	return (!xHeadKey);
}
