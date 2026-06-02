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
#include "watchkey.h"
#include "keypad.h"
#if CONFIG_SPI
#include "spi.h"
#include "spi_plat.h"
#endif


void hw_business_process(void)
{
	iUartInit();
	iMboxInit();
	vCecCallbackInit(CEC_CHIP_T5M);
	vRtcInit();
	//rtc_init();
	vETHMailboxCallback();
	vIRMailboxEnable();
	create_str_task();
#ifdef CONFIG_HWSPINLOCK
	vHwLockInit(HW_SPIN_LOCK0, 0);
#endif
#ifdef CONFIG_WATCHKEY
	vWatchKeyInit();
#endif
	vKeyPadCreate();
#if CONFIG_SPI
	vSpicc1Init();
#if CONFIG_MBSPI
	vMbSpiInit();
#endif
#if CONFIG_SPI_TEST
	vSpicc1Test();
#endif
#endif
#ifdef CONFIG_LEDS
	xLedsStateInit();
#endif
}
