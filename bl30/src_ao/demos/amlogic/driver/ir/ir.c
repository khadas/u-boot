
/*
 * Copyright (C)2018 Amlogic, Inc. All rights reserved.
 *
 * All information contained herein is Amlogic confidential.
 *
 * This software is provided to you pursuant to Software License Agreement
 * (SLA) with Amlogic Inc ("Amlogic"). This software may be used
 * only in accordance with the terms of this agreement.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification is strictly prohibited without prior written permission from
 * Amlogic.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include "FreeRTOS.h"
#include "gpio.h"
#include "util.h"
#include "projdefs.h"
#include "portmacro.h"

#include <unistd.h>
#include "n200_func.h"
#include "common.h"
#include "ir.h"
#include "mailbox_api.h"
#include "stick_mem.h"
#include "ir_drv.h"

static uint8_t ucIsDebugEnable;
static IRPowerKey_t prvDefWakeupList[MAX_KEY_NUM];
static uint8_t ucDefWakeupNum = 0;
static uint16_t usDefWorkMode;

#define IRDebug(fmt, x...)						\
do {									\
	if (ucIsDebugEnable)						\
		iprintf("%sDebug: %s: "fmt, DRIVE_NAME, __func__,  ##x);\
} while (0)

#define IRError(fmt, x...)						\
	iprintf("%sError: %s: "fmt, DRIVE_NAME, __func__,  ##x);

static inline void prvIRRegWrite(uint8_t ucCTL, uint8_t ucAddr, uint32_t ulvalue)
{
	uint32_t ulRegBase = 0;

	if (!IR_BASE_ADDR || !IR_BASE_ADDR_OLD) {
		IRError("IR_BASE_ADDR not found!\n");
		return;
	}

	ulRegBase = IS_LEGACY_CTRL(ucCTL);

	REG32((unsigned long)(ulRegBase + ucAddr)) = ulvalue;
}

static inline uint32_t prvIRRegRead(uint8_t ucCTL, uint8_t ucAddr)
{
	uint32_t ulRegBase = 0;

	if (!IR_BASE_ADDR || !IR_BASE_ADDR_OLD) {
		IRError("IR_BASE_ADDR not found!\n");
		return -1;
	}

	ulRegBase = IS_LEGACY_CTRL(ucCTL);

	return REG32(ulRegBase + ucAddr);
}

/*
static inline void prvIRRegUpdateBit(uint8_t ucCTL, uint8_t ucAddr,
				     uint32_t ulMask, uint32_t ulVal)
{
	uint32_t ulRegBase = 0;

	if (!IR_BASE_ADDR || !IR_BASE_ADDR_OLD) {
		IRError("IR_BASE_ADDR not found!\n");
		return;
	}

	ulRegBase = IS_LEGACY_CTRL(ucCTL);

	REG32_UPDATE_BITS(ulRegBase + ucAddr, ulMask, ulVal);
}
*/

static void vSetIRWorkMode(uint16_t usWorkMode, uint8_t ucWorkCTL)
{
	uint8_t ucRegSize = 0;
	uint8_t i = 0;
	uint32_t ulValue = 0;
	const struct xRegProtocolMethod **xProData;

	xProData = pGetSupportProtocol();

	for (; (*xProData) != NULL;) {
		if ((*xProData)->ucProtocol == usWorkMode)
			break;
		xProData++;
	}

	if (!*xProData) {
		IRError("Not support this type Protocol!\n");
		return;
	}

	/*clear status and disable ir decoder */
	prvIRRegRead(ucWorkCTL, REG_FRAME);
	prvIRRegWrite(ucWorkCTL, REG_REG1, 0x01);

	ucRegSize = (*xProData)->ucRegNum;

	for (; i < ucRegSize; i++)
		prvIRRegWrite(ucWorkCTL, (*xProData)->RegList[i].ucReg,
			      (*xProData)->RegList[i].ulVal);

	/*reset IR decoder when reinstall */
	ulValue = prvIRRegRead(ucWorkCTL, REG_REG1);
	ulValue |= 1;
	prvIRRegWrite(ucWorkCTL, REG_REG1, ulValue);
	ulValue &= ~0x01;
	prvIRRegWrite(ucWorkCTL, REG_REG1, ulValue);
}

void vInitIRWorkMode(uint16_t usWorkMode)
{
	if (ENABLE_LEGACY_CTL(usWorkMode))
		vSetIRWorkMode(LEGACY_IR_CTL_MASK(usWorkMode), LEGACY_CTL);
	else
		prvIRRegWrite(LEGACY_CTL, REG_REG1, 0);

	IRDebug("change mode to 0x%x\n", usWorkMode);
	if (MULTI_IR_CTL_MASK(usWorkMode))
		vSetIRWorkMode(MULTI_IR_CTL_MASK(usWorkMode), MULTI_CTL);
}

static int8_t prvCheckPowerKey(struct IRPowerKey *list, uint8_t num)
{
	struct xIRDrvData *xDrvData;
	IRPowerKey_t *ulPowerKeyList = list;
	uint8_t ucIndex = 0;

	xDrvData = pGetIRDrvData();
	if (!xDrvData->ulFrameCode || !num) {
		IRDebug("invalid key or repeat :0x%x\n", xDrvData->ulFrameCode);
		return 1;
	};

	/* search power key list */
	for ( ;ucIndex < num; ucIndex++) {
		IRDebug("chk: 0x%x\n", ulPowerKeyList[ucIndex].code);
		if (ulPowerKeyList[ucIndex].code == xDrvData->ulFrameCode) {
			xDrvData->ulLastPowerKey = xDrvData->ulFrameCode;
			iprintf("receive the right power key:0x%x\n",
				xDrvData->ulFrameCode);
			if (xDrvData->vIRHandler) {
				xDrvData->vIRHandler(&ulPowerKeyList[ucIndex]);
				return 0;
			}
		}
	}

	return 1;
}

static void vIRInterruptHandler(void)
{
	uint32_t ulDecodeStatus = 0;
	uint8_t ucIndex = 0;
	uint16_t ucCurWorkMode;
	struct xIRDrvData *xDrvData;

	xDrvData = pGetIRDrvData();
	ucCurWorkMode = xDrvData->ucCurWorkMode;

	/*choose controller */
	for (; ucIndex < (ENABLE_LEGACY_CTL(ucCurWorkMode) ? 2:1); ucIndex++) {
		ulDecodeStatus = prvIRRegRead(ucIndex, REG_STATUS);
		if (ulDecodeStatus & 0x08) {
			xDrvData->ucWorkCTL = ucIndex;
			break;
		}
	}

	if (ucIndex == ERROR_CTL) {
		IRError("error interrupt !\n");
		return;
	}

	ulDecodeStatus = prvIRRegRead(xDrvData->ucWorkCTL, REG_STATUS);

	xDrvData->ucIRStatus = STATUS_NORMAL;
	if (ulDecodeStatus & 0x01)
		xDrvData->ucIRStatus = STATUS_REPEAT;

	xDrvData->ulFrameCode = prvIRRegRead(xDrvData->ucWorkCTL, REG_FRAME);

	IRDebug("receive key code :0x%x\n", xDrvData->ulFrameCode);
	if (prvCheckPowerKey(prvDefWakeupList, ucDefWakeupNum))
		prvCheckPowerKey(xDrvData->ulPowerKeyList,
				 xDrvData->ucPowerKeyNum);
}

int8_t ucIsIRInit(void)
{
	struct xIRDrvData *xDrvData;

	xDrvData = pGetIRDrvData();
	return xDrvData->ucIsInit;
}

void vIRInit(uint16_t usWorkMode, uint16_t usGpio, enum PinMuxType func,
	     IRPowerKey_t *ulPowerKeyList, uint8_t ucPowerKeyNum,
	     void (*vIRHandler)(IRPowerKey_t *pkey))
{
	struct xIRDrvData *xDrvData;

	if (ucIsIRInit()) {
		IRError("all ready init\n");
		return;
	}

	if (!IR_INTERRUPT_NUM || !IRQ_NUM_IRIN) {
		IRError("ir irq number not found, ir init failed\n");
		return;
	}

	if (!ucDefWakeupNum &&
	    (ulPowerKeyList == NULL || !ucPowerKeyNum)) {
		IRError("not set power key list, ir init failed\n");
		return;
	}

	xPinmuxSet(usGpio, func);

	xDrvData = pGetIRDrvData();
	xDrvData->ulPowerKeyList = ulPowerKeyList;
	xDrvData->ucPowerKeyNum = ucPowerKeyNum;

	if (usDefWorkMode)
		xDrvData->ucCurWorkMode = usDefWorkMode;
	else
		xDrvData->ucCurWorkMode = usWorkMode;
	vInitIRWorkMode(xDrvData->ucCurWorkMode);
	xDrvData->ulLastPowerKey = 0;
	xDrvData->vIRHandler = vIRHandler;

	RegisterIrq(IRQ_NUM_IRIN, 2, vIRInterruptHandler);
	EnableIrq(IRQ_NUM_IRIN);

	xDrvData->ucIsInit = 1;
}

void vIRDeint(void)
{
	struct xIRDrvData *xDrvData;

	if (!ucIsIRInit())
		return;

	xDrvData = pGetIRDrvData();

	xDrvData->ucIsInit = 0;
	xDrvData->vIRHandler = NULL;

	DisableIrq(IRQ_NUM_IRIN);
	UnRegisterIrq(IRQ_NUM_IRIN);
}

static int8_t prvIRCheckPowerKeyExist(uint32_t framecode)
{
	uint8_t ucIndex;
	struct xIRDrvData *xDrvData = pGetIRDrvData();

	for (ucIndex = 0; ucIndex < ucDefWakeupNum; ucIndex++)
		if (prvDefWakeupList[ucIndex].code == framecode)
			return 1;

	for (ucIndex = 0; ucIndex < xDrvData->ucPowerKeyNum; ucIndex++)
		if (xDrvData->ulPowerKeyList[ucIndex].code == framecode)
			return 1;

	return 0;
}

static void *prvIRGetInfo(void *msg)
{
	uint8_t i, j;
	uint32_t cmd = *(uint32_t *)msg;
	uint32_t *data = (uint32_t *)msg + 1;
	struct xIRDrvData *xDrvData = pGetIRDrvData();

	switch (cmd) {
	case IR_MBOX_CMD_SET_DEBUG_LOG:
		ucIsDebugEnable = data[0];
		break;
	case IR_MBOX_CMD_SET_WAKEUP_LIST:
		for (i = ucDefWakeupNum, j = 0;
		     j < data[0] && i < MAX_KEY_NUM; j++) {
			if (!prvIRCheckPowerKeyExist(data[j + 2])) {
				prvDefWakeupList[i].type = (data[1] >> j) & 0x1;
				prvDefWakeupList[i].code = data[j + 2];
				i++;
			}
		}
		ucDefWakeupNum = i;
		break;
	case IR_MBOX_CMD_GET_WAKEUP_KEY:
		memset(msg, 0, MBOX_BUF_LEN);
		stick_mem_read(STICK_IR_WAKEUP_KEY, msg);
		stick_mem_write(STICK_IR_WAKEUP_KEY, 0);
		break;
	case IR_MBOX_CMD_SET_STATUS:
		if (data[0] == 1)
			vIRInit(MODE_HARD_NEC, 0, PIN_FUNC_INVALID, NULL, 0,
				NULL);
		else if (data[0] == 0)
			vIRDeint();
		else if (data[0] == 2)
			usDefWorkMode = data[1];
		break;
	case IR_MBOX_CMD_GET_PREBOOT_KEY:
		memset(msg, 0, MBOX_BUF_LEN);
		*(uint32_t *)msg = xDrvData->ulLastPowerKey;
		break;
	default:
		break;
	}

	return NULL;
}

void vIRMailboxEnable(void)
{
	int32_t ret;

	ret = xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL, MBX_CMD_GET_IR_INFO,
						    prvIRGetInfo, 1);
	if (ret == MBOX_CALL_MAX) {
		printf("mailbox cmd 0x%x register fail\n", MBX_CMD_GET_IR_INFO);
		return;
	}
}

