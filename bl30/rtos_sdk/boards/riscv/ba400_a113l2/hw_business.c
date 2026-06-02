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
#include "rtc.h"
#include "ir.h"

#ifdef CONFIG_BT_CLOCK_SYNC
#include "bt_clock_sync.h"
#endif

void hw_business_process(void)
{
	iUartInit();
	iMboxInit();
	//	vCecCallbackInit(CEC_CHIP_SC2);
	vRtcInit();
	vETHMailboxCallback();
	vIRMailboxEnable();
	create_str_task();
#ifdef CONFIG_LEDS
	xLedsStateInit();
#endif
#ifdef CONFIG_BT_CLOCK_SYNC
	bt_clock_sync_init();
#endif
}
