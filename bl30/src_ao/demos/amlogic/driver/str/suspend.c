/*
 * Copyright (C) 2014-2018 Amlogic, Inc. All rights reserved.
 *
 * All information contained herein is Amlogic confidential.
 *
 * This software is provided to you pursuant to Software License Agreement
 * (SLA) with Amlogic Inc ("Amlogic"). This software may be used
 * only in accordance with the terms of this agreement.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification is strictly prohibited without prior written permission from
 * Amlogic.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */


#include "FreeRTOS.h" /* Must come first. */
#include "task.h"     /* RTOS task related API prototypes. */
#include "queue.h"    /* RTOS queue related API prototypes. */
#include "timers.h"   /* Software timer related API prototypes. */
#include "semphr.h"   /* Semaphore related API prototypes. */
#include "myprintf.h"

#include <unistd.h>
#include <string.h>

#include "n200_func.h"
#include "common.h"
#include "riscv_encoding.h"
#include "suspend.h"
#include "power.h"

#include "hdmi_cec.h"
#include "vrtc.h"
#include "rtc.h"
#include "mailbox_api.h"
#include "wakeup.h"
#include "stick_mem.h"
#include "pm.h"
#include "irq.h"
#include "uart.h"
#if defined(WIFI_WAKE_CFG) || defined(BT_WAKE_CFG)
#include "wifi_bt_wake.h"
#endif
#include "eth.h"

#ifndef UNUSED
#define UNUSED(x) ((void)x)
#endif

void system_resume(uint32_t pm);
void system_suspend(uint32_t pm);
void set_reason_flag(char exit_reason);
void create_str_task(void);
uint32_t get_reason_flag(void);
void *xMboxGetWakeupReason(void *msg);
void *xMboxClrWakeupReason(void *msg);
void *xMboxGetStickRebootFlag(void *msg);
void set_suspend_flag(void);
void check_poweroff_status(void);

SemaphoreHandle_t xSTRSemaphore = NULL;
QueueHandle_t xSTRQueue = NULL;
SemaphoreHandle_t xSTRFlagSem = NULL;
static uint8_t suspend_flag;
static uint32_t power_mode;

WakeUp_Reason vWakeupReason[] = {
	[UDEFINED_WAKEUP] = { .name = "undefine" },
	[CHARGING_WAKEUP] = { .name = "charging" },
	[REMOTE_WAKEUP] = { .name = "remote" },
	[RTC_WAKEUP] = { .name = "rtc" },
	[BT_WAKEUP] = { .name = "bt" },
	[WIFI_WAKEUP] = { .name = "wifi" },
	[POWER_KEY_WAKEUP] = { .name = "powerkey" },
	[AUTO_WAKEUP] = { .name = "auto" },
	[CEC_WAKEUP] = { .name = "cec" },
	[REMOTE_CUS_WAKEUP] = { .name = "remote_cus" },
	[ETH_PMT_WAKEUP] = { .name = "eth" },
	[CECB_WAKEUP] = { .name = "cecb" },
	[VAD_WAKEUP] = { .name = "vad" },
	[HDMI_RX_WAKEUP] = { .name = "hdmirx_plugin" },
};

__attribute__((weak)) void vETHEnableIrq(void)
{
}

void set_suspend_flag(void)
{
	taskENTER_CRITICAL();
	suspend_flag = 1;
	vETHEnableIrq();
	taskEXIT_CRITICAL();
}

uint8_t get_suspend_flag(void)
{
	return suspend_flag;
}

uint32_t get_power_mode(void)
{
	return power_mode;
}

__attribute__((weak)) void vDDR_suspend(uint32_t st_f)
{
	(void)st_f;
}

__attribute__((weak)) void vDDR_resume(uint32_t st_f)
{
	(void)st_f;
}

__attribute__((weak)) void vRtcAlarmSet(void)
{
}

__attribute__((weak)) void vRtcAlarmClr(void)
{
}

__attribute__((weak)) void store_rtc(void)
{
}

__attribute__((weak)) void vCLK_suspend(uint32_t st_f)
{
	(void)st_f;
}

__attribute__((weak)) void vCLK_resume(uint32_t st_f)
{
	(void)st_f;
}

__attribute__((weak)) void check_poweroff_status(void)
{
	vTaskDelay(pdMS_TO_TICKS(500));
}

void system_resume(uint32_t pm)
{
	uint32_t shutdown_flag = 0;

	if (pm == POWER_MODE_POWER_OFF)
		shutdown_flag = 1;

	vCLK_resume(shutdown_flag);
	/*Need clr alarm ASAP*/
	vRtcAlarmClr();
	str_power_on(shutdown_flag);
	vDDR_resume(shutdown_flag);

#if defined(WIFI_WAKE_CFG) || defined(BT_WAKE_CFG)
#if BL30_SUSPEND_DEBUG_EN
	if (!IS_EN(BL30_BT_WAKEUP_MASK))
#endif
		wifi_bt_wakeup_deinit();
#endif

	str_hw_disable();

	wakeup_ap();
	clear_wakeup_trigger();
	/*Shutdown*/
	if (shutdown_flag) {
		/* Store RTC time for a5 temporarily*/
		store_rtc();
		watchdog_reset_system();
	}
}

void system_suspend(uint32_t pm)
{
	uint32_t shutdown_flag = 0;

	if (pm == POWER_MODE_POWER_OFF)
		shutdown_flag = 1;

	/*Need set alarm ASAP*/
	vRtcAlarmSet();
	str_hw_init();
	/*Set flag befor delay. It can be wakeup during delay*/
	set_suspend_flag();

#if defined(WIFI_WAKE_CFG) || defined(BT_WAKE_CFG)
#if BL30_SUSPEND_DEBUG_EN
	if (IS_EN(BL30_BT_WAKEUP_MASK))
		printf("skip BT wakeup\n");
	else
#endif
		wifi_bt_wakeup_init();
#endif

	/*Wait for FSM switch to off*/
	check_poweroff_status();
	vDDR_suspend(shutdown_flag);
	str_power_off(shutdown_flag);
	vCLK_suspend(shutdown_flag);
}

void set_reason_flag(char exit_reason)
{
	uint32_t val;

	val = REG32(WAKEUP_REASON_STICK_REG) & ~0xff;
	val |= EXIT_REASON_EXTENSION_FLAG;
	val |= (exit_reason & 0x7f);
	REG32(WAKEUP_REASON_STICK_REG) = val;
}

uint32_t get_reason_flag(void)
{
	return REG32(WAKEUP_REASON_STICK_REG) & 0x7f;
}

void *xMboxGetWakeupReason(void *msg)
{
	*(uint32_t *)msg = get_reason_flag();
	return NULL;
}

void *xMboxClrWakeupReason(void *msg)
{
	(void)msg;
	return NULL;
}

void *xMboxGetStickRebootFlag(void *msg)
{
#if (configSUPPORT_STICK_MEM == 1)
	*(uint32_t *)msg = get_stick_reboot_flag();
#else
	UNUSED(msg);
	printf("Don't support stick memory!\r\n");
#endif
	return NULL;
}

void STR_Start_Sem_Give_FromISR(void)
{
	BaseType_t xHigherPriorityTaskWoken;
	xSemaphoreGiveFromISR(xSTRSemaphore, &xHigherPriorityTaskWoken);
}

void STR_Start_Sem_Give(void)
{
	xSemaphoreGive(xSTRSemaphore);
}


void STR_Wakeup_src_Queue_Send_FromISR(uint32_t *src)
{
	BaseType_t xHigherPriorityTaskWoken;
	uint32_t flag = 0;
	UBaseType_t uxSavedInterruptStatus;

	uxSavedInterruptStatus = taskENTER_CRITICAL_FROM_ISR();
	if (suspend_flag) {
		suspend_flag = 0;
		flag = 1;
	}
	taskEXIT_CRITICAL_FROM_ISR(uxSavedInterruptStatus);

	if (flag)
		xQueueSendFromISR(xSTRQueue, src, &xHigherPriorityTaskWoken);
}

void STR_Wakeup_src_Queue_Send(uint32_t *src)
{
	uint32_t flag = 0;

	taskENTER_CRITICAL();
	if (suspend_flag) {
		suspend_flag = 0;
		flag = 1;
	}
	taskEXIT_CRITICAL();

	if (flag)
		xQueueSend(xSTRQueue, src, portMAX_DELAY);
}

void *xMboxSuspend_Sem(void *msg)
{
	power_mode = *(uint32_t *)msg;

#ifdef ACS_DIS_PRINT_FLAG
	enable_bl30_print(1);
#endif

	switch (power_mode & POWER_MODE_MASK) {
	case POWER_MODE_SUSPEND_1:
	case POWER_MODE_SUSPEND_2:
		printf("power_mode: SUSPEND\n");
		break;
	case POWER_MODE_POWER_OFF:
		printf("power_mode: POWER OFF\n");
		break;
	default:
		printf("power_mode: UNKNOWN\n");
		break;
	}

	STR_Start_Sem_Give();

	return NULL;
}

#define FREEZE_ENTER	0x01
#define FREEZE_EXIT	0x02

void *xMboxpm_sem(void *msg);
void *xMboxpm_sem(void *msg)
{
	uint32_t mode = *(uint32_t *)msg;

#ifdef ACS_DIS_PRINT_FLAG
	enable_bl30_print(1);
#endif

	if (mode == FREEZE_ENTER) {
		pm_enter();
	} else if (mode == FREEZE_EXIT) {
		wakeup_ap_from_kernel();
	}

	return NULL;
}

static void vSTRTask( void *pvParameters )
{
	/*make compiler happy*/
	uint32_t buffer = UDEFINED_WAKEUP;
	uint32_t exit_reason = 0;

	(void)pvParameters;
	xSTRQueue = xQueueCreate(STR_QUEUE_LENGTH, STR_QUEUE_ITEM_SIZE);
	configASSERT(xSTRQueue);
	xSTRSemaphore = xSemaphoreCreateBinary();
	configASSERT(xSTRSemaphore);

	/*
	 * The task loop runs for the lifetime of the STR task.
	 */
	/* coverity[no_escape] */
	while (1) {
		xSemaphoreTake(xSTRSemaphore, portMAX_DELAY);
		system_suspend(power_mode);
		while (xQueueReceive(xSTRQueue, &buffer, portMAX_DELAY))
		{
			switch (buffer)
			{
				case REMOTE_WAKEUP:
					exit_reason = REMOTE_WAKEUP;
					break;
				case RTC_WAKEUP:
					exit_reason = RTC_WAKEUP;
					break;
				case BT_WAKEUP:
					exit_reason = BT_WAKEUP;
					break;
				case CEC_WAKEUP:
					exit_reason = CEC_WAKEUP;
					break;
				case CECB_WAKEUP:
					exit_reason = CECB_WAKEUP;
					break;
				case REMOTE_CUS_WAKEUP:
					exit_reason = REMOTE_CUS_WAKEUP;
					break;
				case POWER_KEY_WAKEUP:
					exit_reason = POWER_KEY_WAKEUP;
					break;
				case ETH_PMT_WAKEUP:
					exit_reason = ETH_PMT_WAKEUP;
					break;
				case WIFI_WAKEUP:
					exit_reason = WIFI_WAKEUP;
					break;
				case VAD_WAKEUP:
					exit_reason = VAD_WAKEUP;
					break;
				case HDMI_RX_WAKEUP:
					exit_reason = HDMI_RX_WAKEUP;
					break;
				default:
					printf("unknown exit_reason %d\n", exit_reason);
					set_suspend_flag();
					break;
			}

			if (exit_reason) {
				printf("exit_reason=%d, %s\n",exit_reason, vWakeupReason[exit_reason].name);
				set_reason_flag((char)exit_reason);
				exit_reason = 0;
				system_resume(power_mode);
				goto loop;
			}
		}
		loop: continue;
	}
}

void create_str_task(void)
{
	int ret;

	if (xTaskCreate( vSTRTask, "STR_task", configMINIMAL_STACK_SIZE, NULL, 3, NULL ) < 0)
		printf("STR_task create fail!!\n");

	ret = xInstallRemoteMessageCallbackFeedBack(TEE2AO_CHANNEL, MBX_CMD_SUSPEND,
						xMboxSuspend_Sem, 0);
	if (ret == MBOX_CALL_MAX)
		printf("mbox cmd 0x%x register fail\n", MBX_CMD_SUSPEND);

	ret = xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL, MBX_CMD_GET_WAKEUP_REASON,
					xMboxGetWakeupReason, 1);
	if (ret == MBOX_CALL_MAX)
		printf("mbox cmd 0x%x register fail\n", MBX_CMD_GET_WAKEUP_REASON);

	ret = xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL, MBX_CMD_CLR_WAKEUP_REASON,
					xMboxClrWakeupReason, 0);

	ret = xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL, MBX_CMD_GET_STICK_REBOOT_FLAG,
					xMboxGetStickRebootFlag, 1);
	if (ret == MBOX_CALL_MAX)
		printf("mbox cmd 0x%x register fail\n", MBX_CMD_CLR_WAKEUP_REASON);

	ret = xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL, MBX_CMD_PM_FREEZE,
					xMboxpm_sem, 1);
	if (ret == MBOX_CALL_MAX)
		printf("mbox cmd 0x%x register fail\n", MBX_CMD_PM_FREEZE);
}
