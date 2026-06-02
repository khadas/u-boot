/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_putchar.h"
#if defined(CONFIG_ARM64) || defined(CONFIG_ARM)
#include "serial.h"
#else
#include "uart.h"
#endif

int putchar(int c)
{
#if defined(CONFIG_ARM64) || defined(CONFIG_ARM)
	vSerialPutChar(ConsoleSerial, c);
#else
	vUartPutc(c);
#endif

	return 0;
}
