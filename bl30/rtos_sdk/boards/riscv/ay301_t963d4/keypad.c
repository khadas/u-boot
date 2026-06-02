/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>
#include "FreeRTOS.h"
#include "ir.h"
#include "soc.h"
#include "keypad.h"
#include "gpio.h"
#ifdef CONFIG_SARADC
#include "saradc.h"
#endif
#include "suspend.h"
#include "vad_suspend.h"
#include "common.h"
#include "watchkey.h"

/*KEY ID*/
#define GPIO_KEY_ID_POWER GPIOD_3

#define ADC_KEY_ID_MENU 520

//static void vGpioKeyCallBack(struct xReportEvent event)
//{
//#ifdef KEYPAD_USED
//	uint32_t buf[4] = { 0 };
//
//	switch (event.ulCode) {
//	case GPIO_KEY_ID_POWER:
//		buf[1] = POWER_KEY_WAKEUP;
//		STR_Wakeup_src_Queue_Send_FromISR(buf);
//		break;
//	default:
//		break;
//	}
//#endif
//	printf("GPIOKEY: EVENT 0x%x,%d,%d\n", event.event, event.ulCode,
//	       event.responseTime);
//}

#ifdef CONFIG_SARADC
static void vAdcKeyCallBack(struct xReportEvent event)
{
	uint32_t buf[4] = { 0 };

	switch (event.ulCode) {
	case ADC_KEY_ID_MENU:
#ifdef CONFIG_WATCHKEY
		if (xWatchKeyIsActive(WATCHKEY_ID_ADCKEY)) {
			vWatchKeySetData(WATCHKEY_ID_ADCKEY, event.event, event.ulCode,
					 event.responseTime);
			vWatchKeySetTest(WATCHKEY_ID_ADCKEY, true);
			break;
		}
#endif
		buf[0] = POWER_KEY_WAKEUP;
		STR_Wakeup_src_Queue_Send_FromISR(buf);
		break;
	default:
		break;
	}

	printf("ADCKEY: EVENT 0x%x,%d,%d\n", event.event, event.ulCode,
	       event.responseTime);
}
#endif

struct xGpioKeyInfo gpioKeyInfo[] = {
	/*
	 * GPIO_KEY_INFO(GPIO_KEY_ID_POWER, HIGH, EVENT_SHORT,
	 *		vGpioKeyCallBack, NULL),
	 */
};

#ifdef CONFIG_SARADC
struct xAdcKeyInfo adcKeyInfo[] = {
	ADC_KEY_INFO(ADC_KEY_ID_MENU, 0, SARADC_CH1, EVENT_SHORT, vAdcKeyCallBack, NULL),
};
#endif

void vKeyPadInit(void)
{
#ifdef CONFIG_WATCHKEY
	if (xWatchKeyIsActive(WATCHKEY_ID_ADCKEY))
		vWatchKeyDestroy(WATCHKEY_ID_ADCKEY);
#endif
#ifdef CONFIG_SARADC
	if (vAdcKeyIsEmpty())
		vCreateAdcKey(adcKeyInfo, ARRAY_SIZE(adcKeyInfo));
	vAdcKeyEnable();
#endif
	if (vGpioKeyIsEmpty())
		vCreateGpioKey(gpioKeyInfo, ARRAY_SIZE(gpioKeyInfo));
	vGpioKeyEnable();
}

void vKeyPadDeinit(void)
{
#ifdef CONFIG_SARADC
	vAdcKeyDisable();
#endif
	vGpioKeyDisable();
}

#if defined(CONFIG_SARADC) && defined(CONFIG_WATCHKEY)
static void vWatchKeyCtrl(uint16_t id, bool active)
{
	if (id == WATCHKEY_ID_ADCKEY) {
		if (active)
			vAdcKeyEnable();
		else
			vAdcKeyDisable();
	}
}
#endif

void vKeyPadCreate(void)
{
#ifdef CONFIG_SARADC
	vCreateAdcKey(adcKeyInfo, ARRAY_SIZE(adcKeyInfo));
#ifdef CONFIG_WATCHKEY
	vWatchKeyCreate(WATCHKEY_ID_ADCKEY, vWatchKeyCtrl);
#endif
#endif
	vCreateGpioKey(gpioKeyInfo, ARRAY_SIZE(gpioKeyInfo));
}
