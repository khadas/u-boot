/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */
#include "aml_printf.h"
#include "aml_vsnprintf.h"

#if defined(CONFIG_ARM64) || defined(CONFIG_ARM)
#include "serial.h"
#else
#include "uart.h"
__attribute__((__weak__)) int iUartBufPuts(const char *s);
#endif

static char printbuffer[CONFIG_PRINTF_BUFFER_SIZE];

int printf(const char *fmt, ...)
{
	va_list args;
	char *p = printbuffer;
	int n = 0;
	va_start(args, fmt);
	vsnprintf(p, CONFIG_PRINTF_BUFFER_SIZE, fmt, args);
	va_end(args);

#if defined(CONFIG_ARM64) || defined(CONFIG_ARM)
	while (*p) {
		if ('\n' == *p) {
			vSerialPutChar(ConsoleSerial, '\r');
			n++;
		}
		vSerialPutChar(ConsoleSerial, *p);
		n++;
		p++;
	}
#else
	if (iUartBufPuts) {
		n = iUartBufPuts(printbuffer);
	} else {
		while (*p) {
			if ('\n' == *p) {
				vUartPutc('\r');
				n++;
			}
			vUartPutc(*p);
			n++;
			p++;
		}
	}
#endif

	return n;
}

int iprintf(const char *, ...)	__attribute__((__alias__("printf")))
	__attribute__((nonnull(1)));

int puts(const char *str)
{
#if defined(CONFIG_ARM64) || defined(CONFIG_ARM)
	return vSerialPutString(ConsoleSerial, str);
#else
	return vUartPuts(str);
#endif
}
