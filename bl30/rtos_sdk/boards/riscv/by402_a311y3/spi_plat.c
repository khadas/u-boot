/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "FreeRTOS.h"
#include "common.h"
#include "task.h"
#include "spi.h"
#include "spi_plat.h"

static int xSpiMemCmp(void *src1, void *src2, int len)
{
	u8 *d1 = (u8 *)src1;
	u8 *d2 = (u8 *)src2;
	int i, diff = 0;

	if (!d1 || !d2) {
		printf("\tnull pointer, total %d\n", len);
		return 0;
	}

	for (i = 0; i < len; i++) {
		if (*d1 != *d2) {
			printf("\t%d: 0x%x, 0x%x\n", i, *d1, *d2);
			diff++;
		}
		d1++;
		d2++;
	}

	printf("total %d, diff %d\n", len, diff);
	return diff;
}

static void vSpiMemSet(void *dest, u8 val, int len, u8 step)
{
	u8 *d = (u8 *)dest;
	int i;

	for (i = 0; i < len; i++) {
		*d++ = val & 0xff;
		val += step;
	}
}

static void vSpisg0BoardInit(void)
{
	uint32_t val;

//	xPinmuxSet(GPIOAO_0, PIN_FUNC3);
//	xPinmuxSet(GPIOAO_1, PIN_FUNC3);
//	xPinmuxSet(GPIOAO_2, PIN_FUNC3);
//	xPinmuxSet(GPIOAO_3, PIN_FUNC3);
	val = REG32(PADCTRL_PIN_MUX_REGAO_0);
	val &= 0xFFFF0000;
	val |= 0x3333;
	REG32(PADCTRL_PIN_MUX_REGAO_0) = val;
}

static void vSpisg1BoardInit(void)
{
	uint32_t val;

//	xPinmuxSet(GPIOAO_4, PIN_FUNC3);
//	xPinmuxSet(GPIOAO_5, PIN_FUNC3);
//	xPinmuxSet(GPIOAO_6, PIN_FUNC3);
//	xPinmuxSet(GPIOAO_7, PIN_FUNC3);
	val = REG32(PADCTRL_PIN_MUX_REGAO_0);
	val &= 0xFFFF;
	val |= 0x33330000;
	REG32(PADCTRL_PIN_MUX_REGAO_0) = val;
}

static void vSpiTest(xSpiMaster_t xBusId, BaseType_t xIsSlave)
{
	char *psName = (xIsSlave == pdTRUE) ? "slave" : "master";
	xSpiDevice_t *dev;
	xSpiMessage_t msg;
	u8 dout[260], din[260];
	int count = 0;
	BaseType_t xRet;

	xSpiBoardInfo_t xInfo = {
		.xBusNum = xBusId,
		.uISpeedHz = SPI_DEFAULT_SCLK,
		.uIMode = SPI_DEFAULT_MODE,
		.ucChipSelect = 0,
		.ucBitsPerWord = SPI_DEFAULT_BITSWIDTH
	};

	xSpiTransfer_t xfer = {
		.pvTxBuf = dout,
		.pvRxBuf = din,
		.uILen = ARRAY_SIZE(dout),
		.uISpeedHz = 10000000,
		.uImode = SPI_DEFAULT_MODE,
	};

	xSpiBusInitialize(xBusId, xIsSlave);
	dev = xSpiAddDevice(xInfo);
	xSpiMessageInit(dev, &msg);
	xSpiMessageAddTail(&msg, &xfer);
	while (count++ < 5) {
		if (xIsSlave == pdFALSE)
			vTaskDelay(pdMS_TO_TICKS(10));
		vSpiMemSet(dout, 1, ARRAY_SIZE(dout), count);
		vSpiMemSet(din, 0x5A, ARRAY_SIZE(din), 0);
		xRet = xSpiTransmit(dev, &msg);
		printf("%s %dth xfer ret %d\n", psName, count, (int)xRet);
		if (xRet == pdTRUE)
			xSpiMemCmp(dout, din, ARRAY_SIZE(dout));
	}

	xSpiUnRegisterMaster(pxSpiFindMaster(xBusId));
}

void vSpiMasterTestTask(void *param)
{
	(void)param;
	vSpisg0BoardInit();
	vSpiTest(SPI0, pdFALSE);
	vTaskDelete(NULL);
}

void vSpiSlaveTestTask(void *param)
{
	(void)param;
	vSpisg1BoardInit();
	vSpiTest(SPI1, pdTRUE);
	vTaskDelete(NULL);
}
