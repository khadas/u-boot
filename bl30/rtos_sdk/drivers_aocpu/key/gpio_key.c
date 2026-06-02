/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "keypad.h"
#include "gpio.h"
#include "common.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "FreeRTOS.h"
#include <timers.h>
#include <task.h>

struct xOneGpioKeyInfo {
	enum KeyState keyState;
	uint16_t jitterCount;
	uint16_t keepCount;
	bool ignoreEvent;
	struct xGpioKeyInfo *gpioKeyInfo;
	struct xOneGpioKeyInfo *xNext;
};

static struct xOneGpioKeyInfo *xHeadKey;
static TimerHandle_t xGpioKeyCycleTimer;

/* short press: 40ms */
static uint16_t shortPressCycle = (40 / TIMER_CYCLE_TIME);
/* long press: 8000ms */
static uint16_t longPressCycle = (8000 / TIMER_CYCLE_TIME);

static void prReportEvent(struct xGpioKeyInfo *xKey, uint32_t event)
{
	struct xReportEvent reportEvent;

	reportEvent.ulCode = xKey->keyInitInfo.ulKeyId;
	reportEvent.data = xKey->keyInitInfo.data;
	reportEvent.event = event;
	reportEvent.responseTime = 0;

	if (xKey->keyInitInfo.CallBack)
		xKey->keyInitInfo.CallBack(reportEvent);
}

static void prRunPollFromISR(void)
{
	if (xGpioKeyCycleTimer)
		xTimerChangePeriodFromISR(xGpioKeyCycleTimer, 1, NULL);
}

static void prvDetectGpioKey(TimerHandle_t xTimer)
{
	int uiValue;
	uint8_t isPressingKey = 0;
	struct xOneGpioKeyInfo *xPassBtn = xHeadKey;
	struct xGpioKeyInfo *gpioKeyInfo;

	(void)xTimer;
	for (xPassBtn = xHeadKey; xPassBtn != NULL; xPassBtn = xPassBtn->xNext) {
		gpioKeyInfo = xPassBtn->gpioKeyInfo;

		uiValue = xGpioGetValue(gpioKeyInfo->keyInitInfo.ulKeyId);
		if (xPassBtn->keyState == UP) {
			if (uiValue != gpioKeyInfo->ulInitLevel) {
				isPressingKey = 1;
				/* Waiting for the key to be released (last time) */
				if (xPassBtn->ignoreEvent)
					continue;
				if (xPassBtn->jitterCount < KEY_JITTER_COUNT) {
					xPassBtn->jitterCount++;
					continue;
				}
				xPassBtn->keepCount = xPassBtn->jitterCount;
				xPassBtn->keyState = DOWN;
			}
			xPassBtn->ignoreEvent = false;
			/* Reset jitter count */
			xPassBtn->jitterCount = 0;
		} else if (xPassBtn->keyState == DOWN) {
			isPressingKey = 1;
			/*
			 * Short press and then release, we will report
			 * the short press event after the jitter time has elapsed.
			 */
			if (uiValue == gpioKeyInfo->ulInitLevel) {
				if (xPassBtn->jitterCount < KEY_JITTER_COUNT) {
					xPassBtn->jitterCount++;
					continue;
				}
				if ((xPassBtn->keepCount >= shortPressCycle) &&
				    gpioKeyInfo->keyInitInfo.eventMask & EVENT_SHORT)
					prReportEvent(gpioKeyInfo, EVENT_SHORT);
				xPassBtn->jitterCount = 0;
				xPassBtn->keyState = UP;
				xPassBtn->ignoreEvent = false;
			} else {
				xPassBtn->jitterCount = 0;
				/* We keep counting for the duration of the press */
				if (xPassBtn->keepCount < longPressCycle) {
					xPassBtn->keepCount++;
					continue;
				}
				/*
				 * After reaching the maximum time, we directly
				 * report the event and ignore subsequent events
				 * that occur when the button is released or continuously pressed.
				 */
				if (gpioKeyInfo->keyInitInfo.eventMask & EVENT_LONG) {
					xPassBtn->keyState = UP;
					prReportEvent(gpioKeyInfo, EVENT_LONG);
					xPassBtn->ignoreEvent = true;
				}
			}
		}
	}

	if (isPressingKey)
		xTimerChangePeriod(xGpioKeyCycleTimer, pdMS_TO_TICKS(TIMER_CYCLE_TIME), 0);
}

static void prvAddGpioKey(struct xOneGpioKeyInfo *xKey)
{
	if (!xKey)
		return;
	xKey->xNext = xHeadKey;
	xHeadKey = xKey;
}

static void prvGpioKeyHandler(void)
{
	UBaseType_t uxSavedIntStaus;

	uxSavedIntStaus = taskENTER_CRITICAL_FROM_ISR();
	prRunPollFromISR();
	taskEXIT_CRITICAL_FROM_ISR(uxSavedIntStaus);
}

void vCreateGpioKey(struct xGpioKeyInfo *keyArr, uint16_t keyNum)
{
	struct xOneGpioKeyInfo *xOneKey;
	struct xGpioKeyInfo *gpioKeyInfo;
	uint16_t i;

	if (!xGpioKeyCycleTimer) {
		xGpioKeyCycleTimer =
			xTimerCreate((const char *)"xGpioKeyTimer", 1, pdFALSE, (void *)1,
				     (TimerCallbackFunction_t)prvDetectGpioKey);
		if (!xGpioKeyCycleTimer) {
			printf("GPIOKEY: TIMER FAIL\n");
			return;
		}
	}

	for (i = 0; i < keyNum; i++) {
		xOneKey = pvPortMalloc(sizeof(struct xOneGpioKeyInfo));
		if (xOneKey == NULL)
			goto fail_alloc2;

		gpioKeyInfo = pvPortMalloc(sizeof(struct xGpioKeyInfo));
		if (gpioKeyInfo == NULL)
			goto fail_alloc1;

		memcpy(gpioKeyInfo, &keyArr[i], sizeof(struct xGpioKeyInfo));
		memset(xOneKey, 0, sizeof(struct xOneGpioKeyInfo));
		xOneKey->gpioKeyInfo = gpioKeyInfo;
		prvAddGpioKey(xOneKey);

		printf("GPIOKEY: SETUP %d\n", xOneKey->gpioKeyInfo->keyInitInfo.ulKeyId);
	}

	return;

fail_alloc1:
	vPortFree(xOneKey);
fail_alloc2:
	printf("GPIOKEY: NOMEM %d\n", i);
}

void vGpioKeySetShortPressCycle(uint16_t cycle)
{
	shortPressCycle = cycle;
}

void vGpioKeySetLongPressCycle(uint16_t cycle)
{
	longPressCycle = cycle;
}

void vDestroyGpioKey(void)
{
	struct xOneGpioKeyInfo *xPassBtn, *xTmpBtn;
	uint32_t key_id;

	for (xPassBtn = xHeadKey; xPassBtn != NULL;) {
		key_id = xPassBtn->gpioKeyInfo->keyInitInfo.ulKeyId;

		vPortFree(xPassBtn->gpioKeyInfo);

		xTmpBtn = xPassBtn;
		xPassBtn = xPassBtn->xNext;

		vPortFree(xTmpBtn);

		printf("GPIOKEY: REMOVE %d\n", key_id);
	}

	xHeadKey = NULL;
}

void vGpioKeyEnable(void)
{
	struct xOneGpioKeyInfo *xPassBtn = xHeadKey;
	struct xKeyInitInfo *keyInitInfo;

	for (xPassBtn = xHeadKey; xPassBtn != NULL; xPassBtn = xPassBtn->xNext) {
		/* Reset state */
		xPassBtn->ignoreEvent = false;
		xPassBtn->keyState = UP;
		xPassBtn->jitterCount = 0;
		xPassBtn->keepCount = 0;

		keyInitInfo = &(xPassBtn->gpioKeyInfo->keyInitInfo);

		xPinmuxSet(keyInitInfo->ulKeyId, PIN_FUNC0);
		xGpioSetDir(keyInitInfo->ulKeyId, GPIO_DIR_IN);
		xPinconfSet(keyInitInfo->ulKeyId, (xPassBtn->gpioKeyInfo->ulInitLevel == HIGH) ?
							  PINF_CONFIG_BIAS_PULL_UP :
							  PINF_CONFIG_BIAS_PULL_DOWN);
		xRequestGpioIRQ(keyInitInfo->ulKeyId, prvGpioKeyHandler,
				(xPassBtn->gpioKeyInfo->ulInitLevel == HIGH) ?
					IRQF_TRIGGER_FALLING :
					IRQF_TRIGGER_RISING);
	}
}

void vGpioKeyDisable(void)
{
	struct xOneGpioKeyInfo *xPassBtn = xHeadKey;
	struct xKeyInitInfo *keyInitInfo;

	for (xPassBtn = xHeadKey; xPassBtn != NULL; xPassBtn = xPassBtn->xNext) {
		keyInitInfo = &(xPassBtn->gpioKeyInfo->keyInitInfo);

		vFreeGpioIRQ(keyInitInfo->ulKeyId);
	}
}

int vGpioKeyIsEmpty(void)
{
	return (!xHeadKey);
}
