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
#include "rtc.h"
#include "hw_business.h"
#include "ir.h"

#ifdef CONFIG_SPI
#include "spi.h"
#include "spi_plat.h"
#ifdef CONFIG_SPI_TEST
TaskHandle_t SpiMasterTestTaskHandler;
#endif
#endif

#ifdef CONFIG_AO_AE
#include "ao_ae.h"
#endif

void hw_business_process(void)
{
#ifdef CONFIG_UART
	iUartInit();
#endif

#ifdef CONFIG_MAILBOX
	iMboxInit();
#endif

#ifdef CONFIG_CEC
	vCecCallbackInit(CEC_CHIP_A9);
#endif

#ifdef CONFIG_RTC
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

#ifdef CONFIG_LEDS
	xLedsStateInit();
#endif

#ifdef CONFIG_SPI
	vSpisg0BoardInit();
	xSpiBusInitialize(SPI0, pdFALSE);
#ifdef CONFIG_SPI_TEST
	xTaskCreate(vSpiMasterTestTask, "SpiMaster", configMINIMAL_STACK_SIZE,
		 NULL, 4, &SpiMasterTestTaskHandler);
#endif
#endif

#ifdef CONFIG_AO_AE
	AO_AE_init();
#endif
}
