/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <FreeRTOS.h>
#include <task.h>
#include <semphr.h>
#include "pack_manager.h"

#define DRV_NAME_PREFIX			"PACK: "

struct handler_chain {
	uint16_t type;
	pack_callback cb;
	struct handler_chain *next;
};

static volatile bool status;
static struct handler_chain *chain_head;
static struct handler_chain *chain_tail;
static SemaphoreHandle_t mutex;
static SemaphoreHandle_t semaphore;
static volatile bool sync;

static bool prvDoNothing(uint8_t *dst, uint8_t *src, uint16_t type,
			 uint8_t *payload, uint16_t length)
{
	(void)dst;
	(void)src;
	(void)type;
	(void)payload;
	(void)length;
	/* Do Nothing */
	return false;
}

static void prvPackReceiverTask(void *pvParameters)
{
	TaskHandle_t callerTask = (TaskHandle_t)pvParameters;
	int len;
	uint8_t *dst;
	uint8_t *src;
	uint16_t type;
	uint8_t *payload;
	uint16_t length;
	uint8_t *rxbuff;
	struct handler_chain *handler;

	while (status) {
		/* Notification unregister function */
		if (sync) {
			sync = false;
			xSemaphoreGive(semaphore);
		}

		/* Receive MAC frame */
		len = xMacRecv(&rxbuff);
		if (len < 0)
			continue;

		/* Unpack */
		dst = rxbuff;
		src = rxbuff + MAC_ADDR_LEN;
		type = *(uint16_t *)(rxbuff + MAC_ADDR_LEN * 2);
		type = NTOHS(type);
		payload = rxbuff + MAC_ADDR_LEN * 2 + 2;
		length = len - (payload - rxbuff);
#if defined(DEBUG)
		{
			uint8_t i;

			for (i = 0; i < 6; i++)
				printf("%02X%s", src[i], i < (6-1) ? ":" : " -> ");
			for (i = 0; i < 6; i++)
				printf("%02X%s", dst[i], i < (6-1) ? ":" : " ");
			printf("type:0x%04x", type);

			switch (type) {
			case TYPE_IPv4:
				printf("(IPv4)");
				break;
			case TYPE_ARP:
				printf("(ARP)");
				break;
			case TYPE_IPv6:
				printf("(IPv6)");
				break;
			}
			printf(" payload:%dbytes\n", length);
		}
#endif
		/* Callback */
		for (handler = chain_head; handler; handler = handler->next) {
			if (handler->type == type && handler->cb != prvDoNothing) {
				if (handler->cb(dst, src, type, payload, length))
					break;
			}
		}
		xMacFreePkt(rxbuff);
	}

	/* Notification Deinit function */
	xTaskNotifyGive(callerTask);
	vTaskDelete(NULL);
}

void vPackManagerTypeRegister(uint16_t type, pack_callback cb)
{
	struct handler_chain *handler;

	xSemaphoreTake(mutex, portMAX_DELAY);

	/* Find unused items */
	for (handler = chain_head; handler; handler = handler->next) {
		if (handler->cb == prvDoNothing) {
			handler->type = type;
			handler->cb = cb;
			xSemaphoreGive(mutex);
			return;
		}
	}

	/* Alloc new item */
	handler = pvPortMalloc(sizeof(struct handler_chain));
	configASSERT(handler != NULL);
	handler->type = type;
	handler->cb = cb;
	handler->next = NULL;

	if (chain_head == NULL) {
		chain_head = handler;
		chain_tail = chain_head;
	} else {
		chain_tail->next = handler;
		chain_tail = handler;
	}

	xSemaphoreGive(mutex);
}

void vPackManagerTypeUnregister(uint16_t type, pack_callback cb)
{
	struct handler_chain *handler;

	xSemaphoreTake(mutex, portMAX_DELAY);
	/* Just modify the callback function */
	for (handler = chain_head; handler; handler = handler->next) {
		if (handler->type == type && handler->cb == cb) {
			handler->cb = prvDoNothing;
			/*
			 * Wait for synchronization to ensure that all
			 * callbacks have completed
			 */
			sync = true;
			xSemaphoreTake(semaphore, portMAX_DELAY);
			break;
		}
	}
	xSemaphoreGive(mutex);
}

void vPackManagerSend(uint8_t *dst, uint8_t *src, uint16_t type, void *payload, int length)
{
	xSemaphoreTake(mutex, portMAX_DELAY);
	vMacSendTo(dst, src, HTONS(type), payload, length);
	xSemaphoreGive(mutex);
}

void vPackManagerInit(void)
{
	TaskHandle_t callerTask = xTaskGetCurrentTaskHandle();

	mutex = xSemaphoreCreateMutex();
	configASSERT(mutex != NULL);
	semaphore = xSemaphoreCreateBinary();
	configASSERT(semaphore != NULL);

	status = true;
	xTaskCreate(prvPackReceiverTask, "PackReceiverTask", configMINIMAL_STACK_SIZE,
		    (void *)callerTask, tskIDLE_PRIORITY + 3, NULL);
}

void vPackManagerDeinit(void)
{
	struct handler_chain *handler;

	status = false;
	ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
	vSemaphoreDelete(semaphore);
	vSemaphoreDelete(mutex);

	/* Free all */
	while (chain_head) {
		handler = chain_head;
		chain_head = chain_head->next;
		vPortFree(handler);
	}

	chain_tail = NULL;
}
