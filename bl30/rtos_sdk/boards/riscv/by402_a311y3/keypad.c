/*
 * Copyright (c) 2021-2024 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * BY402 has no key wired to a SoC GPIO: the power key goes to the
 * IP6232 PWRKEY pin and the volume keys to SARADC_CH1 (owned by the
 * kernel adc_keypad driver). The PMIC reports the power key short and
 * long press on its open drain INT pin (GPIOD_2, active low, external
 * pull-up), which is the STR wakeup source.
 *
 * The INT pin is shared with every other PMIC event, so the handler
 * only queues the wakeup; str_power_on() resolves the real source from
 * the pending registers once the PMIC is back in S1 (the I2C bus is
 * not usable in S2).
 */

#include <stdio.h>
#include "FreeRTOS.h"
#include "common.h"
#include "soc.h"
#include "gpio.h"
#include "power.h"
#include "suspend.h"
#include "power_rail.h"

/* PMIC_INT, open drain active low, on the always-on GPIOD bank */
#define PMIC_INT_GPIO	GPIOD_2

static void vPmicIntCallBack(void)
{
	uint32_t buf[4] = { 0 };

	printf("PMIC INT\n");
	buf[0] = POWER_KEY_WAKEUP;
	STR_Wakeup_src_Queue_Send_FromISR(buf);
}

void vPwrKeyWakeInit(void)
{
	xPinmuxSet(PMIC_INT_GPIO, PIN_FUNC0);
	if (xGpioSetDir(PMIC_INT_GPIO, GPIO_DIR_IN) < 0)
		printf("pwrkey: gpio dir set fail\n");
	if (xPinconfSet(PMIC_INT_GPIO, PINF_CONFIG_BIAS_PULL_UP) < 0)
		printf("pwrkey: pinconf fail\n");

	/* the PMIC may not have been reached yet on the first STR pass */
	pm_rail_init();
	/* mask every non-pwrkey INT source so the shared INT line only
	 * reports a key press while the PMIC is asleep
	 */
	pm_rail_int_mask_suspend();
	pm_rail_pwrkey_irq_enable();

	if (xRequestGpioIRQ(PMIC_INT_GPIO, vPmicIntCallBack,
			    IRQF_TRIGGER_FALLING) < 0)
		printf("pwrkey: gpio irq request fail\n");
}

void vPwrKeyWakeDeinit(void)
{
	vFreeGpioIRQ(PMIC_INT_GPIO);
	pm_rail_int_mask_resume();
}
