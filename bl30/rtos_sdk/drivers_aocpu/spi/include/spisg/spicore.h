/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __SPICORE_H
#define __SPICORE_H

#include "spi.h"

#ifdef __cplusplus
extern "C" {
#endif

extern BaseType_t xSpiBusClaimed[SPI_BUS_MAX];

static inline void vSpiMasterSetDevData(xSpiController_t *master, void *data)
{
	master->pvDevData = data;
}

static inline void *pvSpiMasterGetDevData(xSpiController_t *master)
{
	return master->pvDevData;
}

static inline BaseType_t prvIsValidMaster(xSpiMaster_t xMasterId)
{
	return xMasterId < SPI_BUS_MAX;
}

static inline BaseType_t prvIsValidCS(uint8_t ucChipSelect)
{
	return ucChipSelect < SPI_MAX_CS_NUM;
}

static inline BaseType_t IsValidBitsWidth(uint8_t ucBitsPerWord)
{
	BaseType_t xRet = pdFALSE;

	switch (ucBitsPerWord) {
	case 8:
	case 16:
	case 32:
	case 64:
		xRet = pdTRUE;
		break;
	default:
		break;
	}

	return xRet;
}

BaseType_t xSpiRegisterMaster(xSpiController_t *master);
xSpiController_t *pxSpiAllocMaster(unsigned int size);
xSpiDevice_t *pxSpiAllocDevice(xSpiController_t *master);
#ifdef __cplusplus
}
#endif
#endif				/* __SPISG_H */
