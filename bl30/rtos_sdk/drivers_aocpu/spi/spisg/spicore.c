/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "spicore.h"

static List_t xSpiControllerList;
BaseType_t xSpiBusClaimed[SPI_BUS_MAX];

/**
 * pvSpiAllocMaster - allocate SPI master controller
 * @size: how much zeroed driver-private data to allocate; the pointer to this
 *	memory is in the driver_data field of the returned device,
 *	accessible with pvSpiMasterGetDevData().
 */
xSpiController_t *pxSpiAllocMaster(unsigned int size)
{
	xSpiController_t *xMaster;

	xMaster = pvPortMalloc(size + sizeof(*xMaster));
	SPI_CHECK(xMaster, "no mem for master malloc", NULL);

	memset(xMaster, 0, size + sizeof(*xMaster));
	xMaster->xIoMuex = xSemaphoreCreateMutex();
	SPI_CHECK(xMaster->xIoMuex, "create mutex failed", pdFALSE);
	xMaster->xSemaphore = xSemaphoreCreateBinary();
	SPI_CHECK(xMaster->xSemaphore, "create binaryMutex failed", pdFALSE);
	xMaster->ucChipSelectMask = -1;
	vSpiMasterSetDevData(xMaster, &xMaster[1]);

	return xMaster;
}

/**
 * xSpiRegisterMaster - register SPI master controller
 * @master: initialized master, originally from pvSpiAllocMaster()
 */
BaseType_t xSpiRegisterMaster(xSpiController_t *xMaster)
{
	if (!listLIST_IS_INITIALISED(&xSpiControllerList))
		vListInitialise(&xSpiControllerList);

	vListInitialiseItem(&xMaster->xListItem);
	listSET_LIST_ITEM_OWNER(&xMaster->xListItem, xMaster);
	vListInsertEnd(&xSpiControllerList, &xMaster->xListItem);

	return 0;
}

xSpiController_t *pxSpiFindMaster(xSpiMaster_t xMasterId)
{
	xSpiController_t *xMaster;
	unsigned int i = 0;

	while (i++ < listCURRENT_LIST_LENGTH(&xSpiControllerList)) {
		listGET_OWNER_OF_NEXT_ENTRY(xMaster, &xSpiControllerList);
		if (!xMaster)
			return NULL;
		if (xMasterId == xMaster->ucBusNum)
			return xMaster;
	}

	return NULL;
}

BaseType_t xSpiUnRegisterMaster(xSpiController_t *xMaster)
{
	xSpiController_t *xSpiMaster;
	xSpiController_t *xTmpMaster;
	xSpiDevice_t *xSpiDev;
	BaseType_t xRet = pdFALSE;
	UBaseType_t i = 0;

	xSpiMaster = pxSpiFindMaster(xMaster->ucBusNum);
	SPI_CHECK(xSpiMaster, "invalid master", pdFALSE);

	while (i++ < listCURRENT_LIST_LENGTH(&xSpiMaster->xSlaveList)) {
		listGET_OWNER_OF_NEXT_ENTRY(xSpiDev, &xSpiMaster->xSlaveList);
		if (!xSpiDev)
			return pdFALSE;
		if (uxListRemove(&xSpiDev->xListItem) == pdFALSE)
			return pdFALSE;
		vPortFree(xSpiDev);
	}

	i = 0;
	while (i++ < listCURRENT_LIST_LENGTH(&xSpiControllerList)) {
		listGET_OWNER_OF_NEXT_ENTRY(xTmpMaster, &xSpiControllerList);
		if (xSpiMaster == xTmpMaster) {
			if (uxListRemove(&xSpiMaster->xListItem) == pdFALSE)
				return pdFALSE;
			vPortFree(xSpiMaster);
			xRet = pdTRUE;
			break;
		}
	}

	taskENTER_CRITICAL();
	xSpiBusClaimed[xMaster->ucBusNum] = pdFALSE;
	taskEXIT_CRITICAL();

	return xRet;
}

xSpiDevice_t *pxSpiAllocDevice(xSpiController_t *xMaster)
{
	xSpiDevice_t *xSpiDev;

	xSpiDev = pvPortMalloc(sizeof(*xSpiDev));
	SPI_CHECK(xSpiDev, "no mem for slave malloc", NULL);

	memset(xSpiDev, 0, sizeof(*xSpiDev));
	xSpiDev->pxController = xMaster;
	vListInitialiseItem(&xSpiDev->xListItem);
	listSET_LIST_ITEM_OWNER(&xSpiDev->xListItem, xSpiDev);
	vListInsertEnd(&xMaster->xSlaveList, &xSpiDev->xListItem);

	return xSpiDev;
}

BaseType_t xSpiUnRegisterSlave(xSpiDevice_t *xSpiDev)
{
	xSpiController_t *xSpiMaster;
	xSpiDevice_t *xSlave;
	BaseType_t xRet = pdFALSE;
	UBaseType_t i = 0;

	xSpiMaster = xSpiDev->pxController;
	SPI_CHECK(xSpiMaster, "invalid master", pdFALSE);

	while (i++ < listCURRENT_LIST_LENGTH(&xSpiMaster->xSlaveList)) {
		listGET_OWNER_OF_NEXT_ENTRY(xSlave, &xSpiMaster->xSlaveList);
		if (xSpiDev == xSlave) {
			if (uxListRemove(&xSpiDev->xListItem) == pdFALSE)
				return pdFALSE;
			vPortFree(xSpiDev);
			xRet = pdTRUE;
			break;
		}
	}

	return xRet;
}

void xSpiMessageInit(xSpiDevice_t *pxSpiDev, xSpiMessage_t *pxSpiMsg)
{
	memset(pxSpiMsg, 0, sizeof(*pxSpiMsg));
	pxSpiMsg->pxSpiDev = pxSpiDev;
	vListInitialise(&pxSpiMsg->xTransferList);
}

void xSpiMessageAddTail(xSpiMessage_t *pxSpiMsg, xSpiTransfer_t *pxSpiXfer)
{
	vListInitialiseItem(&pxSpiXfer->xListItem);
	listSET_LIST_ITEM_OWNER(&pxSpiXfer->xListItem, pxSpiXfer);
	vListInsertEnd(&pxSpiMsg->xTransferList, &pxSpiXfer->xListItem);
}

BaseType_t xSpiTransmit(xSpiDevice_t *pxSpiDevice, xSpiMessage_t *pxMsg)
{
	xSpiController_t	*pxSpiMaster;
	xSpiDevice_t		*pxSpiDev;
	BaseType_t xRet	=	pdFALSE;
	UBaseType_t i = 0;

	SPI_CHECK(pxSpiDevice, "error invalid device", pdFALSE);
	pxSpiMaster = pxSpiDevice->pxController;
	SPI_CHECK(pxSpiMaster, "invalid master", pdFALSE);
	SPI_CHECK(listLIST_IS_INITIALISED(&pxSpiMaster->xSlaveList),
		"error invalid master", pdFALSE);
	while (i++ < listCURRENT_LIST_LENGTH(&pxSpiMaster->xSlaveList)) {
		listGET_OWNER_OF_NEXT_ENTRY(pxSpiDev, &pxSpiMaster->xSlaveList);
		if (pxSpiDev == pxSpiDevice) {
			xRet = pdTRUE;
			break;
		}
	}

	if (!xRet)
		return xRet;

	xRet = pxSpiMaster->transfer_one_message(pxSpiDevice, pxMsg);

	return xRet;
}
