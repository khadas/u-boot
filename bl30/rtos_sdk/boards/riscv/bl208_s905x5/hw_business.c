/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include "leds_state.h"
#include "common.h"
#include "uart.h"
#include "eth.h"
#include "mailbox-api.h"
#include "hdmi_cec.h"
#include "suspend.h"
#include "vrtc.h"
#include "hw_business.h"
#include "ir.h"
#if CONFIG_HWCRYPTO
#include "hwcrypto.h"
#endif

void hw_business_process(void)
{
	iUartInit();
	iMboxInit();
	//	vCecCallbackInit(CEC_CHIP_SC2);
	vRtcInit();
	//rtc_init();
	vETHMailboxCallback();
	vIRMailboxEnable();
	create_str_task();
#ifdef CONFIG_LEDS
	xLedsStateInit();
#endif
#if CONFIG_HWCRYPTO
	vVDMAInit();
#endif
}
