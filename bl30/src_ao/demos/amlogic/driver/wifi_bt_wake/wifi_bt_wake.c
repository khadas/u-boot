/*
 * Copyright (C)2018 Amlogic, Inc. All rights reserved.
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
#include "mailbox_api.h"
#ifdef configSUPPORT_STICK_MEM
#include "stick_mem.h"
#endif
#include "wifi_bt_wake.h"

#define WIFI_WAKEUP_PIN_INIT_LEVEL 1

#define MSLEEP(ms) vTaskDelay(pdMS_TO_TICKS(ms))
#define UDELAY(us) udelay(us)

#define BT_DELAY_INTERVAL 40
#define BT_WAKEUP_SPEC_DELAY 1000

#define MBTAG "AOCPU"

#ifdef WIFI_WAKE_CFG

#ifndef WIFI_WAKE_HOST
#define WIFI_WAKE_HOST GPIOX_7
#endif

#ifndef WIFI_PWREN
#define WIFI_PWREN GPIOX_6
#endif

#endif

#ifdef BT_WAKE_CFG

#ifndef BT_WAKE_HOST
#define BT_WAKE_HOST GPIOX_18
#endif

#ifndef BT_EN
#define BT_EN GPIOX_17
#endif

/* amlbt waveform sample */
#define BIT_PERIOD_VAL   5  // ms
#define BIT_PERIOD       (BIT_PERIOD_VAL*1000)
#define BIT_QUANTITY     16

#define ERROR_RANGE	    300

typedef enum {
	STATE_IDLE = 0,
	STATE_RUN  = 1,
} SAMPLE_FSM;

typedef struct {
	SAMPLE_FSM state;
	uint32_t key_code;
	unsigned long long last_us;
	uint16_t offset;
	uint16_t value;
} rcu_sample_info;

static rcu_sample_info sample_info = {
	.state = STATE_IDLE,
	.key_code = 0,
	.last_us = 0,
	.offset = 0,
	.value = 0,
};

#if (DBG_IO == true)
/* bt wake spec */
typedef struct {
	uint32_t key_code;
	unsigned long long diff_time;
	uint16_t offset;
	uint16_t value;
} test_info;

static test_info test[BIT_QUANTITY*2] = {{0}};
static uint16_t test_cnt = 0;
#endif

/* bt wake spec */
typedef struct {
	uint32_t wake_reason;
	uint32_t key_code;
} rcu_wake_info;

static rcu_wake_info rcu_info[] = {
	{BT_WAKEUP,         0xFE00},
	{REMOTE_CUS_WAKEUP, 0xFF4A},
	{BT_WAKEUP,         0xFAAA},
};

#endif

typedef struct {
	unsigned int idx;
	char *dev_name;
} dev_info;

static const dev_info bt_info[] = {
	{BT_IDX_AML,      "aml_"},
	{BT_IDX_QCA6174,  "qca6174"},
	{BT_IDX_RTL,      "rtl"    },
};

static unsigned int bt_mod_idx = 0;

unsigned int get_bt_mod_idx(void)
{
	return bt_mod_idx;
}

static void set_bt_mod_idx(unsigned int idx)
{
#ifndef configSUPPORT_STICK_MEM
	(void)idx;
#else
	INFO("set bt_mod_idx:%u", idx);
	stick_mem_write(STICK_BT_MOD_IDX, idx);
#endif
}

static void *mbox_bt_name(void *msg)
{
	if (msg) {
		INFO("[%s]:from ARM REE:%s", MBTAG, (char *)msg);

		char *w1_name = "aml_w1";

		if (strlen(msg) == strlen(w1_name) && memcmp(msg, w1_name, strlen(w1_name)) == 0)
			goto out;

		for (unsigned int i = 0; i < sizeof(bt_info)/sizeof(dev_info); i++) {
			if (memcmp(msg, bt_info[i].dev_name, strlen(bt_info[i].dev_name)) == 0) {
				bt_mod_idx = bt_info[i].idx;
				goto out;
			}
		}
	}

out:
	set_bt_mod_idx(bt_mod_idx);
	return NULL;
}

void register_bt_rpc_callback(void)
{
	int ret;

	ret = xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL, MBX_CMD_SET_MID,
		mbox_bt_name, 0);
	if (ret == MBOX_CALL_MAX)
		INFO("[%s]:mbox cmd 0x%x register fail", MBTAG, MBX_CMD_SET_MID);
}

#if defined(BT_WAKE_CFG)
/* In case of wifi/bt wake host gpio is pulled down already;
 * irq won't be triggered, wakeup directly.
 * Currently not used by wifi on trunk.
 */
static void wakeup_special_handle(uint16_t gpio_en, uint16_t gpio_wake, uint32_t key_val)
{
	if (xGpioGetValue(gpio_en)) {       // if pulled up
		if (!xGpioGetValue(gpio_wake)) {
			INFO("already low, wakeup:%u", key_val);
			STR_Wakeup_src_Queue_Send(&key_val);
		}
	}
}

static void read_bt_mod_idx(void)
{
#ifdef CONFIG_STICK_MEM
	stick_mem_read(STICK_BT_MOD_IDX, &bt_mod_idx);
	INFO("read bt_mod_idx:%u", bt_mod_idx);
#endif
}

static BaseType_t wakeup_task_init(TaskFunction_t task_callback, const char * const name,
	TaskHandle_t * const task, void * const pvParameters)
{
	BaseType_t ret = xTaskCreate(task_callback, name, configMINIMAL_STACK_SIZE,
		pvParameters, 3, task);
	if (ret != pdPASS)
		INFO("%s:create failed", name);
	else
		DBG("%s:create success", name);

	return ret;
}

static void wakeup_task_deinit(TaskHandle_t *task, uint16_t gpio)
{
	if (task != NULL && *task != NULL) {
		DBG("free irq gpio:%u", gpio);
		vFreeGpioIRQ(gpio);
		vTaskDelete(*task);
		*task = NULL;
	}
}
#endif

#ifdef WIFI_WAKE_CFG
static void wifi_wakeup_irq_handler(void)
{
	uint32_t reason = WIFI_WAKEUP;

	vDisableGpioIRQ(WIFI_WAKE_HOST);
	INFO("wifi: wakeup detected by IRQ");
	STR_Wakeup_src_Queue_Send_FromISR(&reason);
}

static void wifi_wakeup_init(void)
{
	uint32_t reason = WIFI_WAKEUP;
	uint32_t detectCount = 100;
	int level = 0;

/* Add logic for reversing WiFi chipen compatibility,
 * Support certain board types
 * Low power level is considered as WiFi power on
 */
#ifndef WIFI_PWREN_ACTIVE_LOW
	if (!xGpioGetValue(WIFI_PWREN)) {
#else
	if (xGpioGetValue(WIFI_PWREN)) {
#endif
		INFO("wifi: power off detected");
		return;
	}
	(void)xPinmuxSet(WIFI_WAKE_HOST, PIN_FUNC0);
	(void)xGpioSetDir(WIFI_WAKE_HOST, GPIO_DIR_IN);
	if (WIFI_WAKEUP_PIN_INIT_LEVEL) {
		(void)xPinconfSet(WIFI_WAKE_HOST, PINF_CONFIG_BIAS_PULL_UP);
		(void)xRequestGpioIRQ(WIFI_WAKE_HOST, wifi_wakeup_irq_handler,
			IRQF_TRIGGER_FALLING);
	} else {
		(void)xPinconfSet(WIFI_WAKE_HOST, PINF_CONFIG_BIAS_PULL_DOWN);
		(void)xRequestGpioIRQ(WIFI_WAKE_HOST, wifi_wakeup_irq_handler,
			IRQF_TRIGGER_RISING);
	}
	INFO("wifi: request gpio IRQ done.");
	while (detectCount > 0) {
		level = xGpioGetValue(WIFI_WAKE_HOST);
		if (level != WIFI_WAKEUP_PIN_INIT_LEVEL) {
			INFO("wifi wakeup detected");
			STR_Wakeup_src_Queue_Send(&reason);
			return;
		}
		detectCount--;
		UDELAY(10);
	}
}

static void wifi_wakeup_deinit(void)
{
	vFreeGpioIRQ(WIFI_WAKE_HOST);
}
#endif

#ifdef BT_WAKE_CFG
static TaskHandle_t bt_task;
static TimerHandle_t bt_spec_timer;
static bool bt_spec_flag = true;

static void vBTWakeup(void)
{
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;

	vDisableGpioIRQ(BT_WAKE_HOST);
	bt_spec_flag = false;
	vTaskNotifyGiveFromISR(bt_task, &xHigherPriorityTaskWoken);
	portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/* For some modules, bt_wake_host level has been low since entering suspend */
static void bt_spec_timer_handler(TimerHandle_t xTimer)
{
	(void)xTimer;

	INFO("bt_spec_flag:%d", bt_spec_flag);

	if (bt_spec_flag)
		wakeup_special_handle(BT_EN, BT_WAKE_HOST, BT_WAKEUP);
}

static void bt_spec_timer_init(void)
{
	bt_spec_flag = true;

	if (!bt_spec_timer) {
		bt_spec_timer = xTimerCreate("bt_spec_timer", pdMS_TO_TICKS(BT_WAKEUP_SPEC_DELAY),
			pdFALSE, NULL, bt_spec_timer_handler);

		if (bt_spec_timer)
			xTimerStart(bt_spec_timer, 0);
	}
}

static void bt_spec_timer_deinit(void)
{
	if (bt_spec_timer) {
		xTimerDelete(bt_spec_timer, 0);
		bt_spec_timer = NULL;
	}
}

static void bt_wakeup_task(void *args)
{
	uint32_t key_val, flag = 0;

	UNUSED(args);

	/*
	 * The while loop is necessary for bt wakeup task,
	 */
	/* coverity[no_escape] */
	while (1) {
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
		flag = 0;

		vTaskDelay(pdMS_TO_TICKS(BT_DELAY_INTERVAL));  // waiting fall to low level
		while (flag < 20) {
			if (!xGpioGetValue(BT_WAKE_HOST)) {  // detected as low level
				flag++;
			} else {
				break;
			}
			vTaskDelay(pdMS_TO_TICKS(BT_DELAY_INTERVAL));
		}

/* power key: 200ms low level; judgment range <=240ms; netflix key: 400ms~500ms low level;
 * judgment range 240~560ms; correcting clock inaccuracies 2 ticks≈40ms
 */
		if ((flag > 0) && (flag <= 7)) {
			INFO("power key:%u ms", (flag*BT_DELAY_INTERVAL));
			key_val = BT_WAKEUP;
			STR_Wakeup_src_Queue_Send(&key_val);
		} else if ((flag > 7) && (flag <= 14)) {
			INFO("netflix key:%u ms", (flag*BT_DELAY_INTERVAL));
			key_val = REMOTE_CUS_WAKEUP;
			STR_Wakeup_src_Queue_Send(&key_val);
		} else if (flag > 14) {
			INFO("any key:%u ms", (flag*BT_DELAY_INTERVAL));
			key_val = BT_WAKEUP;
			STR_Wakeup_src_Queue_Send(&key_val);
		} else {
			INFO("unknown key:%u ms, redetect", (flag*BT_DELAY_INTERVAL));
			vEnableGpioIRQ(BT_WAKE_HOST);
		}
	}
}

static void vBTWakeup_aml(void)
{
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
	unsigned long long current_us, offset;
	uint16_t value;

	current_us = timere_read_us();

	if (!xGpioGetValue(BT_WAKE_HOST)) {
		value = 0;
	} else {
		value = 1;
	}

	if (sample_info.state == STATE_IDLE) {
		if (value == 0) {  // keycode msb bit low level
			sample_info.key_code = 0;
			sample_info.last_us = 0;
			sample_info.offset = 0;
			sample_info.value = 0;
			sample_info.state = STATE_RUN;

			vTaskNotifyGiveFromISR(bt_task, &xHigherPriorityTaskWoken);
			portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
		} else {
			INFO("mismatch start bit");
		}
	} else {
		offset = (current_us - sample_info.last_us)/(BIT_PERIOD - ERROR_RANGE);

#if (DBG_IO == true)
		if (offset == 0) {
			if (test_cnt < (sizeof(test)/sizeof(test_info))) {
				test[test_cnt].key_code = sample_info.key_code;
				test[test_cnt].diff_time = current_us - sample_info.last_us;
				test[test_cnt].offset = 0xff;
				test[test_cnt].value = 0xff;
				test_cnt++;
			}
		}
#endif
		while (offset--) {
			if (sample_info.offset >= BIT_QUANTITY)
				return;

			sample_info.key_code |= (sample_info.value << sample_info.offset);
			sample_info.offset++;

#if (DBG_IO == true)
			if (test_cnt < (sizeof(test)/sizeof(test_info))) {
				test[test_cnt].key_code = sample_info.key_code;
				test[test_cnt].diff_time = current_us - sample_info.last_us;
				test[test_cnt].offset = sample_info.offset;
				test[test_cnt].value = sample_info.value;
				test_cnt++;
			}
#endif
		}
	}

	sample_info.last_us = current_us;
	sample_info.value = value;
}

static void bt_wakeup_task_aml(void *args)
{
	uint32_t i;

	UNUSED(args);
	sample_info.state = STATE_IDLE;

	/*
	 * The while loop is necessary for bt wakeup task,
	 */
	/* coverity[no_escape] */
	while (1) {
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
		INFO("bt_wakeup_task wakeup");
		if (sample_info.state == STATE_IDLE) {
			INFO("abnormal sample state");
			continue;
		}

		/* wait exceed (BIT_PERIOD_VAL*BIT_PERIOD) ms */
		vTaskDelay(pdMS_TO_TICKS((BIT_PERIOD_VAL*BIT_QUANTITY) + 20));
		vDisableGpioIRQ(BT_WAKE_HOST);

#if (DBG_IO == true)
		DBG("test_cnt:%d,remain bit:%d", test_cnt, (BIT_QUANTITY - sample_info.offset));
		for (i = 0; i < test_cnt; i++) {
			DBG("key_code:0x%08X", test[i].key_code);
			DBG("diff_time:%u", (uint32_t)test[i].diff_time);
			DBG("offset:%d,value:%d", test[i].offset, test[i].value);
		}
		memset(test, 0, sizeof(test));
		test_cnt = 0;
#endif

		while (sample_info.offset < BIT_QUANTITY) {
			sample_info.key_code |= (sample_info.value << sample_info.offset);
			DBG("remain offset:%d,value:%d", sample_info.offset, sample_info.value);
			DBG("remain key_code:0x%08X", sample_info.key_code);
			sample_info.offset++;
		}

		INFO("key_code:0x%08X,offset:%d", sample_info.key_code, sample_info.offset);

		for (i = 0; i < sizeof(rcu_info)/sizeof(rcu_wake_info); i++) {
			if (rcu_info[i].key_code == sample_info.key_code) {
				INFO("wake_reason:%d", rcu_info[i].wake_reason);
				STR_Wakeup_src_Queue_Send(&(rcu_info[i].wake_reason));
				break;
			}

			DBG("key_code:0x%08X,i:%d", sample_info.key_code, i);
		}

		if (i >= sizeof(rcu_info)/sizeof(rcu_wake_info)) {
			INFO("mismatch key_code:0x%08X,retry", sample_info.key_code);
			sample_info.state = STATE_IDLE;
			vEnableGpioIRQ(BT_WAKE_HOST);
		}
	}
}
#endif

void wifi_bt_wakeup_init(void)
{
#if defined(BT_WAKE_CFG)
	read_bt_mod_idx();
#endif

#ifdef WIFI_WAKE_CFG
	wifi_wakeup_init();
#endif

#ifdef BT_WAKE_CFG
	if (get_bt_mod_idx() != BT_IDX_AML) {
		if (wakeup_task_init(bt_wakeup_task, "bt_wakeup", &bt_task, NULL) == pdPASS) {
			(void)xPinmuxSet(BT_WAKE_HOST, PIN_FUNC0);
			(void)xGpioSetDir(BT_WAKE_HOST, GPIO_DIR_IN);
			(void)xPinconfSet(BT_WAKE_HOST, PINF_CONFIG_BIAS_PULL_UP);
			(void)xRequestGpioIRQ(BT_WAKE_HOST, vBTWakeup, IRQF_TRIGGER_FALLING);

			bt_spec_timer_init();
		}
	} else {
		if (wakeup_task_init(bt_wakeup_task_aml, "bt_wakeup", &bt_task, NULL) == pdPASS) {
			(void)xPinmuxSet(BT_WAKE_HOST, PIN_FUNC0);
			(void)xGpioSetDir(BT_WAKE_HOST, GPIO_DIR_IN);
			(void)xPinconfSet(BT_WAKE_HOST, PINF_CONFIG_BIAS_PULL_UP);
			(void)xRequestGpioIRQ(BT_WAKE_HOST, vBTWakeup_aml, IRQF_TRIGGER_BOTH);
		}
	}
#endif
}

void wifi_bt_wakeup_deinit(void)
{
#ifdef WIFI_WAKE_CFG
	wifi_wakeup_deinit();
#endif

#ifdef BT_WAKE_CFG
	wakeup_task_deinit(&bt_task, BT_WAKE_HOST);
	bt_spec_timer_deinit();
#endif
}

