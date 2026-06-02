/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include "leds_state.h"
#include "hw_business.h"
#include "uart.h"
#include "eth.h"
#include "common.h"
#include "mailbox-api.h"
#include "hdmi_cec.h"
#include "suspend.h"
#include "vrtc.h"
#include "hwspinlock.h"
#include "ir.h"

void hw_business_process(void)
{
#ifdef CONFIG_UART
	iUartInit();
#endif

#ifdef CONFIG_MAILBOX
	iMboxInit();
#endif

#ifdef CONFIG_CEC
	vCecMBoxCallbackInit();
#endif
	vRtcInit();
	//rtc_init();
#ifdef CONFIG_ETHERNET
	vETHMailboxCallback();
#endif

#ifdef CONFIG_IR
	vIRMailboxEnable();
#endif

#ifdef CONFIG_STR
	create_str_task();
#endif

#ifdef CONFIG_HWSPINLOCK
	vHwLockInit(HW_SPIN_LOCK0, 0);
#endif

#ifdef CONFIG_LEDS
	xLedsStateInit();
#endif
}
