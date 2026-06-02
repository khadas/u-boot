/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include "common.h"
#ifdef CONFIG_UART
#include "uart.h"
#endif
#ifdef CONFIG_MAILBOX
#include "mailbox-api.h"
#endif
#ifdef CONFIG_CEC
#include "hdmi_cec.h"
#endif
#ifdef CONFIG_VRTC
#include "vrtc.h"
#endif
#ifdef CONFIG_ETH
#include "eth.h"
#endif
#ifdef CONFIG_STR
#include "suspend.h"
#endif
#ifdef CONFIG_IR
#include "ir.h"
#endif
#ifdef CONFIG_LEDS
#include "leds_state.h"
#endif
#include "hw_business.h"

void hw_business_process(void)
{
#ifdef CONFIG_UART
	iUartInit();
#endif
#ifdef CONFIG_MAILBOX
	iMboxInit();
#endif
#ifdef CONFIG_CEC
	vCecCallbackInit(CEC_CHIP_S8D);
#endif
#ifdef CONFIG_VRTC
	vRtcInit();
	//rtc_init();
#endif
#ifdef CONFIG_ETH
	vETHMailboxCallback();
#endif
#ifdef CONFIG_IR
	vIRMailboxEnable();
#endif
#ifdef CONFIG_STR
	create_str_task();
#endif
#ifdef CONFIG_LEDS
	xLedsStateInit();
#endif
}
