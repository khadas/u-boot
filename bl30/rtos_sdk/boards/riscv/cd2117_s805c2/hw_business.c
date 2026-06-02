/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include "common.h"
#include "hw_business.h"
#include "uart.h"
#ifdef CONFIG_MAILBOX
#include "mailbox-api.h"
#endif
#ifdef CONFIG_CEC
#include "hdmi_cec.h"
#endif
#ifdef CONFIG_VRTC
#include "vrtc.h"
#endif
#ifdef CONFIG_ETHERNET
#include "eth.h"
#endif
#ifdef CONFIG_IR
#include "ir.h"
#endif
#ifdef CONFIG_STR
#include "suspend.h"
#endif
#ifdef CONFIG_HWSPINLOCK
#include "hwspinlock.h"
#endif
#ifdef CONFIG_LEDS
#include "leds_state.h"
#endif

void hw_business_process(void)
{
	iUartInit();

#ifdef CONFIG_MAILBOX
	iMboxInit();
#endif

#ifdef CONFIG_CEC
	vCecCallbackInit(CEC_CHIP_S1B);
#endif

#ifdef CONFIG_VRTC
	vRtcInit();
#endif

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
	//vHwLockInit(HW_SPIN_LOCK0, 0);
#endif

#ifdef CONFIG_LEDS
	xLedsStateInit();
#endif
}
