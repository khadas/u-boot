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
 *//*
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
#include "common.h"
#include "timer_source.h"
#include "register.h"
#include "FreeRTOS.h"
#include "mailbox_api.h"
#include "timers.h"
#include "vrtc.h"
#include "suspend.h"
#include "soc.h"
#include "util.h"
#include "semphr.h"
#include "stick_mem.h"
#include "interrupt_control_eclic.h"

#define RTC_ALARM_MAX \
	((uint32_t)((uint64_t)((TickType_t)~(TickType_t)0) * 1000 / configTICK_RATE_HZ / 1000))

#undef TAG
#define TAG "VRTC"

static uint32_t ulCurTime, ulBaseTime;
static TimerHandle_t xRTCUpdTimer;

static void prvRtcSet(uint32_t ulValue)
{
	taskENTER_CRITICAL();
#ifdef CONFIG_STICK_MEM
	if (stick_mem_write(STICK_VRTC, ulValue))
		printf("[%s]: set vrtc failed\n", TAG);
#else
	REG32(VRTC_STICKY_REG) = ulValue;

#endif
	taskEXIT_CRITICAL();
}

static void prvRtcGet(uint32_t *ulValue)
{
	taskENTER_CRITICAL();
#ifdef CONFIG_STICK_MEM
	if (stick_mem_read(STICK_VRTC, (unsigned int *)ulValue))
		printf("[%s]: get vrtc failed\n", TAG);
#else
	*ulValue = REG32(VRTC_STICKY_REG);
#endif
	taskEXIT_CRITICAL();
}

static void prvRtcUpdHandler(TimerHandle_t xTimer)
{
	(void)xTimer;

	ulCurTime += (timere_read() - ulBaseTime);
	ulBaseTime = timere_read();
	prvRtcSet(ulCurTime);
}

static void prvRtcUpdStart(void)
{
	if (xRTCUpdTimer)
		xTimerStart(xRTCUpdTimer, 0);
}

static void prvRtcUpdStop(void)
{
	if (xRTCUpdTimer)
		xTimerStop(xRTCUpdTimer, 0);
}

static void prvRtcUpdInit(void)
{
	xRTCUpdTimer = xTimerCreate("UpdRTCTimer", pdMS_TO_TICKS(1000), pdTRUE,
			  NULL, prvRtcUpdHandler);

	prvRtcGet(&ulCurTime);
	ulBaseTime = timere_read();
	prvRtcUpdStart();
}

static void *xMboxSetRtc(void *msg)
{
	unsigned int val = *(uint32_t *)msg;

	prvRtcUpdStop();
	prvRtcSet(val);
	ulCurTime = val;
	ulBaseTime = timere_read();
	prvRtcUpdStart();

	return NULL;
}

static void *xMboxGetRtc(void *msg)
{
	uint32_t val = 0;

	prvRtcGet(&val);
	memset(msg, 0, MBOX_BUF_LEN);
	*(uint32_t *)msg = val;

	return NULL;
}

#ifndef CONFIG_DISABLE_RTC_WAKEUP
static TimerHandle_t xRTCAlrmTimer;
/* determine whether needs to trigger timer interrupt */
static int alarm_mbox_enabled;

void vRtcAlarmSet(void)
{
	uint32_t val = 0;

	if (xRTCAlrmTimer) {
		if (xTimerIsTimerActive(xRTCAlrmTimer)) {
			val = (xTimerGetExpiryTime(xRTCAlrmTimer) - xTaskGetTickCount()) /
			       configTICK_RATE_HZ;
		} else {
			val = REG32(VRTC_PARA_REG);
			if (val) {
				if (val > RTC_ALARM_MAX) {
					printf("[%s]: alarm %u exceeds max\n", TAG, val);
					val = RTC_ALARM_MAX;
				}
				xTimerChangePeriod(xRTCAlrmTimer, pdMS_TO_TICKS((uint64_t)val * 1000), 0);
			}
		}
		if (val)
			printf("[%s]: alarm val=%d S\n", TAG, val);
	}
}

void vRtcAlarmClr(void)
{
	if (alarm_mbox_enabled)
		return;

	if (xRTCAlrmTimer && xTimerIsTimerActive(xRTCAlrmTimer))
		xTimerStop(xRTCAlrmTimer, 0);
}

static void prvRtcAlarmHandler(TimerHandle_t xTimer)
{
	uint32_t buf[4] = { 0 };
#ifdef VRTC_TIMER_CTRL
	uint32_t reg = 0;
#endif

	(void)xTimer;

	REG32(VRTC_PARA_REG) = 0;
	if (get_suspend_flag()) {
		buf[0] = RTC_WAKEUP;
		printf("[%s]: vrtc alarm fired\n", TAG);
		STR_Wakeup_src_Queue_Send(buf);
	}
#ifdef VRTC_TIMER_CTRL
	if (alarm_mbox_enabled) {
		reg = VRTC_TIMER_THRESHOLD_MASK & VRTC_TIMER_THRESHOLD_COUNT;
		REG32(VRTC_TIMER) = reg;
		/* enable timer(vrtc used) */
		REG32(VRTC_TIMER_CTRL) |= VRTC_TIMER_ENABLE;
	}
#endif
}

static void vRtcAlarmInit(void)
{
	xRTCAlrmTimer = xTimerCreate("Timer", pdMS_TO_TICKS(1000), pdFALSE,
			NULL, prvRtcAlarmHandler);
}

static void *xMboxEnableRtcAlrm(void *msg)
{
	uint32_t val = *(uint32_t *)msg;
	uint32_t alarm;

	if (xRTCAlrmTimer) {
		if (val) {
			alarm = REG32(VRTC_PARA_REG);
			if (alarm) {
				if (alarm > RTC_ALARM_MAX) {
					printf("[%s]: alarm %u exceeds max\n", TAG, alarm);
					alarm = RTC_ALARM_MAX;
				}
				xTimerChangePeriod(xRTCAlrmTimer, pdMS_TO_TICKS((uint64_t)alarm * 1000), 0);
				alarm_mbox_enabled = 1;
			}
		} else {
			/* clear alarm */
			REG32(VRTC_PARA_REG) = 0;
#ifdef VRTC_TIMER_CTRL
			/* disable timer(vrtc used) */
			REG32(VRTC_TIMER_CTRL) &= ~VRTC_TIMER_ENABLE;
#endif
			if (xTimerIsTimerActive(xRTCAlrmTimer))
				xTimerStop(xRTCAlrmTimer, 0);
			alarm_mbox_enabled = 0;
		}
	}

	return NULL;
}

#ifdef VRTC_TIMER_CTRL
static void vRTCTimerInterruptHandler(void)
{
	/**
	 * the oneshot interrupt mode of timerd still triggers periodically,
	 * so, when the interrupt occurs, it need to promptly disabled.
	 */
	REG32(VRTC_TIMER_CTRL) &= ~VRTC_TIMER_ENABLE;
}
#endif
#endif

void vRtcInit(void)
{
	int ret;
#if defined(VRTC_TIMER_CTRL) && !defined(CONFIG_DISABLE_RTC_WAKEUP)
	uint32_t reg = 0;
#endif

	printf("[%s]: init vrtc\n", TAG);

	ret = xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL, MBX_CMD_SET_RTC,
						    xMboxSetRtc, 0);
	if (ret == MBOX_CALL_MAX)
		printf("[%s]: mbox cmd 0x%x register fail\n", TAG, MBX_CMD_SET_RTC);

	ret = xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL, MBX_CMD_GET_RTC,
						    xMboxGetRtc, 1);
	if (ret == MBOX_CALL_MAX)
		printf("[%s]: mbox cmd 0x%x register fail\n", TAG, MBX_CMD_GET_RTC);
#ifndef CONFIG_DISABLE_RTC_WAKEUP
	/* enable vrtc alarm mbox callback */
	ret = xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL, MBX_CMD_RTC_ENABLE_ALRM,
						    xMboxEnableRtcAlrm, 0);
	if (ret == MBOX_CALL_MAX)
		printf("[%s]: mbox cmd 0x%x register fail\n", TAG, MBX_CMD_RTC_ENABLE_ALRM);
#ifdef VRTC_TIMER_CTRL
	/* config timerd param */
	reg = REG32(VRTC_TIMER_CTRL);
	reg |= ((VRTC_TIMER_CLK_SEL & (VRTC_TIMER_CLK_1US << VRTC_TIMER_CLK_SHIFT)) |
		(VRTC_TIMER_MODE & (VRTC_TIMER_MODE_ONESHOT << VRTC_TIMER_MODE_SHIFT)));
	reg &= ~VRTC_TIMER_ENABLE;
	REG32(VRTC_TIMER_CTRL) = reg;

	ret = RegisterIrq(IRQ_NUM_TIMERD, 6, vRTCTimerInterruptHandler);
	if (ret)
		printf("VRTC timer Register err, ret = %d\n", ret);
	EnableIrq(IRQ_NUM_TIMERD);
#endif
	vRtcAlarmInit();
#endif
	prvRtcUpdInit();
}
