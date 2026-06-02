/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sw_business.h"
#include "register.h"
#ifdef CONFIG_PM
#include "pm.h"
#endif
#include "uart.h"

#ifdef CONFIG_WIFI_BT_WAKE
#include "wifi_bt_wake.h"
#endif

#ifdef CONFIG_ALIVE_CHECK
#include "alive_check.h"
#endif

#ifdef CONFIG_BL30_LOG_SAVE
#include "ring_buffer.h"
#endif

#define BRINGUP_TEST	(0)

#if BRINGUP_TEST
#include <stdio.h>
#include "FreeRTOS.h"
#include "FreeRTOS.h"
#include "timers.h"

#define TEST_TIMER_PERIOD		(500)	// ms
#define TEST_TASK1_DELAY		(1000)	// ms
#define TEST_TASK2_DELAY		(500)	// ms

/* Timer handle */
TimerHandle_t xSoftTimer = NULL;

static void vPrintSystemStatus(TimerHandle_t xTimer) {
	(void)xTimer;
	taskENTER_CRITICAL();
	printf("Timer ...\n");
	taskEXIT_CRITICAL();
}

static void vPrintTask1( void *pvParameters )
{
	/*make compiler happy*/
	(void)pvParameters;

	for ( ;; )
	{
		printf("vPTask1...\n");
		vTaskDelay(pdMS_TO_TICKS(TEST_TASK1_DELAY));
	}
}

static void vPrintTask2( void *pvParameters )
{
	/*make compiler happy*/
	(void)pvParameters;

	vTaskDelay(pdMS_TO_TICKS(TEST_TASK2_DELAY));
	for ( ;; )
	{
		printf("vPTask2...\n");
		vTaskDelay(pdMS_TO_TICKS(TEST_TASK2_DELAY));
	}
}
#endif

void sw_business_process(void)
{
#if BRINGUP_TEST
	// Create timer
	xSoftTimer = xTimerCreate("Timer", pdMS_TO_TICKS(TEST_TIMER_PERIOD), pdTRUE, NULL, vPrintSystemStatus);

	printf("Starting timer ...\n");
	xTimerStart(xSoftTimer, 0);

	xTaskCreate( vPrintTask1, "Print1", configMINIMAL_STACK_SIZE, NULL, 2, NULL );
	xTaskCreate( vPrintTask2, "Print2", configMINIMAL_STACK_SIZE, NULL, 2, NULL );
#endif
#ifdef CONFIG_PM
	find_static_power_dev();
#endif
#if defined(ACS_DIS_PRINT_FLAG) && defined(CONFIG_STICK_MEM)
	if (*(volatile uint32_t *)(ACS_DIS_PRINT_REG) & ACS_DIS_PRINT_FLAG)
		vBL30PrintControlInit();
#endif

#ifdef CONFIG_BL30_LOG_SAVE
	vBL30RealLogRefreshInit();
#endif

#ifdef CONFIG_WIFI_BT_WAKE
	register_bt_rpc_callback();
#endif

#ifdef CONFIG_ALIVE_CHECK
	vARMAliveCheckInit();
#endif
}

