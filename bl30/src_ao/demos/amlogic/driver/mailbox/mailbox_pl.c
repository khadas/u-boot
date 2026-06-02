
/*
 *  Copyright (C) 2014-2018 Amlogic, Inc. All rights reserved.
 *
 *  All information contained herein is Amlogic confidential.
 *
 */

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <util.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "n200_func.h"
#include "uart.h"
#include "common.h"
#include "riscv_encoding.h"

#include "mailbox_soc.h"
#include "mailbox_common.h"
#include "mailbox_htbl.h"
#include "mailbox_api.h"
#include "mailbox_rpc_test.h"

#define MBTAG "AOCPU"
#define PRINT_DBG(...)	//printf(__VA_ARGS__)
#define PRINT_ERR(...)	printf(__VA_ARGS__)
#define PRINT(...)	printf(__VA_ARGS__)

#if (configMAX_PRIORITIES < 2)
#error configMAX_PRIORITIES should no less than 3
#endif

#define AO_MBOX_ONLY_SYNC	1
#define MHU_MB_TASK_PRIORITIES (configMAX_PRIORITIES - 1)

void *g_tbl_ao;
void *pvClientIdTab;
struct xClientMboxChan *pxReeMboxChan;
struct xClientMboxChan *pxTeeMboxChan;
TaskHandle_t ReembHandler;
TaskHandle_t TeembHandler;
static uint32_t ulReeSyncTaskWake;
static uint32_t ulTeeSyncTaskWake;
struct mboxPackInfo syncReeMbInfo;
struct mboxPackInfo syncTeeMbInfo;

static void vGetPayload(uint32_t addr, void *data, size_t size)
{
	if (size > MAILBOX_BUFFER_SIZE) {
		PRINT_ERR("get payload invalid size %d\n", size);
		size = MAILBOX_BUFFER_SIZE;
	}

	PRINT_DBG("%s: addr:0x%x, 0x%x\n", __func__,
			(unsigned int)addr, size);
	if (data != NULL)
		pvMboxMemCpy((void *)(uintptr_t)data, (void *)(uintptr_t)addr, size);
}

static void prvBuildPayload(uint32_t addr, void *data, size_t size)
{
	if (size > MAILBOX_BUFFER_SIZE) {
		PRINT_ERR("build payload invalid size %d\n", size);
		size = MAILBOX_BUFFER_SIZE;
	}

	PRINT_DBG("%s: addr:0x%x\n", __func__, (unsigned int)addr);
	if (data != NULL) {
		pvMboxMemSet((void *)(uintptr_t)addr, 0, MAILBOX_BUFFER_SIZE);
		pvMboxMemCpy((void *)(uintptr_t)addr, (void *)(uintptr_t)data, size);
	}
}

/* ARMTEE to AOCPU mailbox handler */
static void vAoRevTeeMboxHandler(uint32_t mbox)
{
	BaseType_t xYieldRequired = pdFALSE;
	struct mboxPackInfo mbInfo = {0};
	union MbStat_in st_in;
	uint32_t ulMbCmd, ulSize, ulSync;
	uint32_t ulRdAddr = 0;
	uint32_t ulClrAddr = 0;

	UNUSED(mbox);
	DisableIrq(MAILBOX_AOCPU_TEE_IRQ);
	PRINT_DBG("[%s]: Teembox 0x%x\n", MBTAG, (unsigned int)mbox);
	st_in.reg = REG32(pxTeeMboxChan->pxMboxChan->ulStatAddr);
	ulRdAddr = pxTeeMboxChan->pxMboxChan->ulRdAddr;
	ulClrAddr = pxTeeMboxChan->pxMboxChan->ulClrAddr;

	if (st_in.reg == 0 || ulRdAddr == 0) {
		PRINT_ERR("[%s] invalid mbox status or address!\n", MBTAG);
		vClrMboxStats(ulClrAddr);
		ClearPendingIrq(MAILBOX_AOCPU_TEE_IRQ);
		EnableIrq(MAILBOX_AOCPU_TEE_IRQ);
		return;
	}

	ulMbCmd = st_in.st.cmd;
	ulSize = st_in.st.size;
	ulSync = st_in.st.sync;
	PRINT_DBG("[%s]: 0x%x, 0x%x, 0x%x, 0x%x\n", MBTAG,
			(unsigned int)mbox,
			(unsigned int)ulMbCmd,
			(unsigned int)ulSize,
			(unsigned int)ulSync);

	if (ulMbCmd == 0) {
		PRINT_ERR("[%s] mbox cmd is 0, cannot match\n", MBTAG);
		vClrMboxStats(ulClrAddr);
		ClearPendingIrq(MAILBOX_AOCPU_TEE_IRQ);
		EnableIrq(MAILBOX_AOCPU_TEE_IRQ);
		return;
	}

	if (ulSize != 0)
		vGetPayload(ulRdAddr, &mbInfo.mbdata, ulSize);

	PRINT_DBG("%s taskid: 0x%llx\n", MBTAG, mbInfo.mbdata.taskid);
	PRINT_DBG("%s complete: 0x%llx\n", MBTAG, mbInfo.mbdata.complete);
	PRINT_DBG("%s ullclt: 0x%llx\n", MBTAG, mbInfo.mbdata.ullclt);

	switch (ulSync) {
	case MB_SYNC:
		if (ulTeeSyncTaskWake) {
			PRINT_ERR("TeeSyncTaskWake Busy\n");
			break;
		}
		PRINT_DBG("[%s]: SYNC\n", MBTAG);
		mbInfo.ulCmd = ulMbCmd;
		mbInfo.ulSize = ulSize;
		pvMboxMemCpy(&syncTeeMbInfo, &mbInfo, sizeof(struct mboxPackInfo));
		vTaskNotifyGiveFromISR(TeembHandler, &xYieldRequired);
		portYIELD_FROM_ISR(xYieldRequired);
		break;
	case MB_ASYNC:
#ifdef AO_MBOX_ONLY_SYNC
		PRINT_DBG("[%s]: ASYNC no support\n", MBTAG);
		vClrMboxStats(ulClrAddr);
		ClearPendingIrq(MAILBOX_AOCPU_REE_IRQ);
		EnableIrq(MAILBOX_AOCPU_TEE_IRQ);
#endif
		break;
	default:
		PRINT_ERR("[%s]: Not SYNC or ASYNC, Fail\n", MBTAG);
		vClrMboxStats(ulClrAddr);
		ClearPendingIrq(MAILBOX_AOCPU_TEE_IRQ);
		EnableIrq(MAILBOX_AOCPU_TEE_IRQ);
		break;
	}
}

static void vTeeSyncTask(void *pvParameters)
{
	uint32_t ulWrAddr;
	uint32_t ulClrAddr;
	int index = 0;

	(void)pvParameters;
	ulWrAddr = pxTeeMboxChan->pxMboxChan->ulWrAddr;
	ulClrAddr = pxTeeMboxChan->pxMboxChan->ulClrAddr;

	/*
	 * The while loop is necessary for mailbox TEE sync task.
	 */
	/* coverity[no_escape] */
	while (1) {
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
		PRINT_DBG("[%s]:TeeSyncTask\n", MBTAG);

		index = mailbox_htbl_invokeCmd(g_tbl_ao, syncTeeMbInfo.ulCmd,
					       syncTeeMbInfo.mbdata.data);
		PRINT_DBG("[%s]:MbSyncTask mbox:%d\n", MBTAG, mbox);
		if (index != 0) {
			if (index == MAX_ENTRY_NUM) {
				pvMboxMemSet(&syncTeeMbInfo.mbdata.data, 0,
					 sizeof(syncTeeMbInfo.mbdata.data));
				syncTeeMbInfo.mbdata.status = ACK_FAIL;
				if (ulWrAddr)
					prvBuildPayload(ulWrAddr, &syncTeeMbInfo.mbdata,
							sizeof(syncTeeMbInfo.mbdata));
				PRINT_DBG("[%s]: undefine cmd or no callback\n", MBTAG);
			} else {
				PRINT_DBG("[%s]:MbSyncTask rev len:%d\n", MBTAG,
					  sizeof(syncTeeMbInfo.mbdata));
				syncTeeMbInfo.mbdata.status = ACK_OK;
				if (ulWrAddr)
					prvBuildPayload(ulWrAddr, &syncTeeMbInfo.mbdata,
							sizeof(syncTeeMbInfo.mbdata));
			}
		}

		vEnterCritical();
		PRINT_DBG("[%s]:MbSync clear mbox:0x%lx\n", MBTAG, mbox);
		ulTeeSyncTaskWake = 0;
		vClrMboxStats(ulClrAddr);
		ClearPendingIrq(MAILBOX_AOCPU_TEE_IRQ);
		EnableIrq(MAILBOX_AOCPU_TEE_IRQ);
		vExitCritical();
	}
}

/* ARMREE to AOCPU mailbox handler */
static void vAoRevReeMboxHandler(uint32_t mbox)
{
	BaseType_t xYieldRequired = pdFALSE;
	struct mboxPackInfo mbInfo = {0};
	union MbStat_in st_in;
	uint32_t ulMbCmd, ulSize, ulSync;
	uint32_t ulRdAddr = 0;
	uint32_t ulClrAddr = 0;

	UNUSED(mbox);
	DisableIrq(MAILBOX_AOCPU_REE_IRQ);
	PRINT_DBG("[%s]: Reembox %d\n", MBTAG, mbox);
	st_in.reg = REG32(pxReeMboxChan->pxMboxChan->ulStatAddr);
	ulRdAddr = pxReeMboxChan->pxMboxChan->ulRdAddr;
	ulClrAddr = pxReeMboxChan->pxMboxChan->ulClrAddr;
	if (st_in.reg == 0 || ulRdAddr == 0) {
		PRINT_ERR("[%s] invalid mbox status or address!\n", MBTAG);
		vClrMboxStats(ulClrAddr);
		ClearPendingIrq(MAILBOX_AOCPU_REE_IRQ);
		EnableIrq(MAILBOX_AOCPU_REE_IRQ);
		return;
	}

	ulMbCmd = st_in.st.cmd;
	ulSize = st_in.st.size;
	ulSync = st_in.st.sync;
	PRINT_DBG("[%s]: 0x%x, 0x%x, 0x%x, 0x%x\n", MBTAG,
			(unsigned int)mbox,
			(unsigned int)ulMbCmd,
			(unsigned int)ulSize,
			(unsigned int)ulSync);

	if (ulMbCmd == 0) {
		PRINT_ERR("[%s] mbox cmd is 0, cannot match\n", MBTAG);
		vClrMboxStats(ulClrAddr);
		ClearPendingIrq(MAILBOX_AOCPU_REE_IRQ);
		EnableIrq(MAILBOX_AOCPU_REE_IRQ);
		return;
	}

	if (ulSize != 0)
		vGetPayload(ulRdAddr, &mbInfo.mbdata, ulSize);

	PRINT_DBG("%s taskid: 0x%llx\n", MBTAG, mbInfo.mbdata.taskid);
	PRINT_DBG("%s complete: 0x%llx\n", MBTAG, mbInfo.mbdata.complete);
	PRINT_DBG("%s ullclt: 0x%llx\n", MBTAG, mbInfo.mbdata.ullclt);

	switch (ulSync) {
	case MB_SYNC:
		if (ulReeSyncTaskWake) {
			PRINT("ulReeSyncTaskWake Busy\n");
			break;
		}
		PRINT_DBG("[%s]: SYNC\n", MBTAG);
		ulReeSyncTaskWake = 1;
		mbInfo.ulCmd = ulMbCmd;
		mbInfo.ulSize = ulSize;
		pvMboxMemCpy(&syncReeMbInfo, &mbInfo, sizeof(struct mboxPackInfo));
		vTaskNotifyGiveFromISR(ReembHandler, &xYieldRequired);
		portYIELD_FROM_ISR(xYieldRequired);
		break;
	case MB_ASYNC:
#ifdef AO_MBOX_ONLY_SYNC
		PRINT_ERR("[%s]: ASYNC no support\n", MBTAG);
		vClrMboxStats(ulClrAddr);
		ClearPendingIrq(MAILBOX_AOCPU_REE_IRQ);
		EnableIrq(MAILBOX_AOCPU_REE_IRQ);
#endif
		break;
	default:
		PRINT_ERR("[%s]: Not SYNC or ASYNC, Fail\n", MBTAG);
		vClrMboxStats(ulClrAddr);
		ClearPendingIrq(MAILBOX_AOCPU_REE_IRQ);
		EnableIrq(MAILBOX_AOCPU_REE_IRQ);
		break;
	}
}

#if (configENABLE_MAILBOX_SEND != 0)
/* AOCPU to remote mailbox ACK handler */
static void vAoAckMboxHandler(uint32_t mbox)
{
	uint32_t addr = ulRevAddrMbox(mbox);
	struct mbHeadInfo mbHead;
	BaseType_t xYieldRequired = pdFALSE;

	DisableIrq(MAILBOX_AOCPU_REEACK_IRQ);
	PRINT_DBG("[%s]: AO ACK handler, mboxid = %d\n", MBTAG,
			(unsigned int)mbox);
	xGetPayloadHead(addr, &mbHead);
	if (mbHead.taskid)
		vTaskNotifyGiveFromISR((TaskHandle_t)((uint32_t)mbHead.taskid), &xYieldRequired);
	ClearPendingIrq(MAILBOX_AOCPU_REEACK_IRQ);
	EnableIrq(MAILBOX_AOCPU_REEACK_IRQ);
	portYIELD_FROM_ISR(xYieldRequired);
}
#endif

static void vReeSyncTask(void *pvParameters)
{
	uint32_t ulWrAddr;
	uint32_t ulClrAddr;
	int index = 0;

	(void)pvParameters;
	ulWrAddr = pxReeMboxChan->pxMboxChan->ulWrAddr;
	ulClrAddr = pxReeMboxChan->pxMboxChan->ulClrAddr;

	/*
	 * The while loop is necessary for mailbox REE sync task.
	 */
	/* coverity[no_escape] */
	while (1) {
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
		PRINT_DBG("[%s]:ReeSyncTask\n", MBTAG);

		index = mailbox_htbl_invokeCmd(g_tbl_ao, syncReeMbInfo.ulCmd,
					       syncReeMbInfo.mbdata.data);
		PRINT_DBG("[%s]:MbSyncTask mbox:%d\n", MBTAG, mbox);
		if (index != 0) {
			if (index == MAX_ENTRY_NUM) {
				pvMboxMemSet(&syncReeMbInfo.mbdata.data, 0,
					 sizeof(syncReeMbInfo.mbdata.data));
				syncReeMbInfo.mbdata.status = ACK_FAIL;
				if (ulWrAddr)
					prvBuildPayload(ulWrAddr, &syncReeMbInfo.mbdata,
							sizeof(syncReeMbInfo.mbdata));
				PRINT_DBG("[%s]: undefine cmd or no callback\n", MBTAG);
			} else {
				PRINT_DBG("[%s]:SyncTask rev len:%d\n", MBTAG,
					  sizeof(syncReeMbInfo.mbdata));
				syncReeMbInfo.mbdata.status = ACK_OK;
				if (ulWrAddr)
					prvBuildPayload(ulWrAddr, &syncReeMbInfo.mbdata,
							sizeof(syncReeMbInfo.mbdata));
			}
		}

		vEnterCritical();
		PRINT_DBG("[%s]:Ree Sync clear mbox:%d\n", MBTAG, ulWrAddr);
		ulReeSyncTaskWake = 0;
		vClrMboxStats(ulClrAddr);
		ClearPendingIrq(MAILBOX_AOCPU_REE_IRQ);
		EnableIrq(MAILBOX_AOCPU_REE_IRQ);
		vExitCritical();
	}
}

static void vMboxHandleReeIsr(void)
{
	vAoRevReeMboxHandler(REE2AO_CHANNEL);
}

#if (configENABLE_MAILBOX_SEND != 0)
static void vMboxHandleReeAckIsr(void)
{
	vAoAckMboxHandler(AO2REE_CHANNEL);
}
#endif

static void vMboxHandleTeeIsr(void)
{
	vAoRevTeeMboxHandler(TEE2AO_CHANNEL);
}

int iMboxInit(void)
{
	int ret;

	PRINT("[%s]: mailbox pl init start\n", MBTAG);
	mailbox_htbl_init(&g_tbl_ao);
	iMboxClientIdTabInit(&pvClientIdTab);

	/* Request mailbox channel for remote core to AOCPU */
	pxReeMboxChan = xMboxRequestChan(REE2AO_DRV);
	pxTeeMboxChan = xMboxRequestChan(TEE2AO_DRV);

	/* Register and enable mailbox IRQ */
	RegisterIrq(MAILBOX_AOCPU_REE_IRQ, 6, vMboxHandleReeIsr);
	RegisterIrq(MAILBOX_AOCPU_TEE_IRQ, 6, vMboxHandleTeeIsr);
#if (configENABLE_MAILBOX_SEND != 0)
	RegisterIrq(MAILBOX_AOCPU_REEACK_IRQ, 6, vMboxHandleReeAckIsr);
	EnableIrq(MAILBOX_AOCPU_REEACK_IRQ);
#endif
	EnableIrq(MAILBOX_AOCPU_REE_IRQ);
	EnableIrq(MAILBOX_AOCPU_TEE_IRQ);

	xTaskCreate(vTeeSyncTask, "AoTeeSyncTask", configMINIMAL_STACK_SIZE, 0,
		    MHU_MB_TASK_PRIORITIES, (TaskHandle_t *)&TeembHandler);

	xTaskCreate(vReeSyncTask, "AoReeSyncTask", configMINIMAL_STACK_SIZE, 0,
		    MHU_MB_TASK_PRIORITIES, (TaskHandle_t *)&ReembHandler);

#if (configENABLE_MAILBOX_SEND != 0)
	vInitMboxChLock();
#endif
	ret = vRpcUserCmdInit();

	PRINT("[%s]: mailbox pl init end\n", MBTAG);
	return ret;
}

#if (configENABLE_MAILBOX_SEND != 0)
int iMboxTransData(struct xClientMboxChan *pxChan, struct xMboxData *pxData)
{
	struct mboxData xMboxData;
	uint32_t ulSize;
	union MbStat_in xMboxStatIn;
	struct MbStat *pxMboxStat;
	uint32_t ulVal = 0;
	uint8_t ucChId;
	uint8_t ucClientId;
	int iRet = 0;

	ucClientId = pxChan->ucClientChId;
	ucChId = pxChan->pxMboxChan->ucMboxChId;
	SEND_VALID_CHANNEL(ucChId);
	PRINT_DBG("[%s]: mboxid = %ld\n", MBTAG, ucChId);
	PRINT_DBG("[%s]: cmd = 0x%x\n", MBTAG, (unsigned int)pxData->ulCmd);
	PRINT_DBG("[%s]: set_addr = 0x%x\n", MBTAG,
			(unsigned int)pxChan->pxMboxChan->ulSetAddr);

	xMuteLock(pxChan->pxMboxChan->xLock);
	ulSize = pxData->ucTxSize + sizeof(struct mbHeadInfo);
	pxMboxStat = &xMboxStatIn.st;
	pxMboxStat->cmd = pxData->ulCmd;
	pxMboxStat->size = ulSize;
	pxMboxStat->sync = MB_ASYNC;
	strncpy((char *)xMboxData.data, pxData->pvTxbuf, pxData->ucTxSize);
	xMboxData.taskid = (uint32_t)(void *)xTaskGetCurrentTaskHandle();
	xMboxData.status = ucClientId;
	xMboxData.complete = 0;
	prvBuildPayload(pxChan->pxMboxChan->ulWrAddr, &xMboxData, ulSize);
	PRINT_DBG("[%s]: set command 0x%x\n", MBTAG, pxMboxStat->cmd);
	vSetMboxStats(pxChan->pxMboxChan->ulSetAddr, xMboxStatIn.st);
	ulVal = ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(3000));
	if (ulVal == 0) {
		PRINT_ERR("[%s]: mailbox transfer message time out!\n", MBTAG);
		xMboxData.taskid = 0;
		xMboxData.status = 0;
		prvBuildPayload(pxChan->pxMboxChan->ulWrAddr, &xMboxData, ulSize);
		xMboxStatIn.reg = 0;
		vSetMboxStats(pxChan->pxMboxChan->ulSetAddr, xMboxStatIn.st);
		iRet = -1;
	} else {
		PRINT_DBG("[%s]: task wait ACK done\n", MBTAG);
		iRet = pdTRUE;
	}
	xMuteUnlock(pxChan->pxMboxChan->xLock);

	return iRet;
}
#endif
