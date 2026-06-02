/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "spisg.h"

#ifdef CONFIG_SPIAO
static uint32_t prvuISpiRegBase[SPI_BUS_MAX] = {SPI0_BASE_ADDR, SPI1_BASE_ADDR, SPI2_BASE_ADDR};
#else
static uint32_t prvuISpiRegBase[SPI_BUS_MAX] = {SPI0_BASE_ADDR, SPI1_BASE_ADDR};
#endif

#ifdef SPISG_MBOX_ENABLE
/*
 * initial SPIBUS first then use following Mbox Interface
 * xSpiBusInitialize(SPIx, IsSlave);
 */
uint32_t uITxAddr;
uint32_t uIRxAddr;
uint32_t uIDataLen;
uint8_t uICmdLen;
TaskHandle_t SpiMasterTaskHandler;

xSpiBoardInfo_t xSlaveInfo = {
	.xBusNum = SPI0,
	.uISpeedHz = SPI_DEFAULT_SCLK,
	.uIMode = SPI_DEFAULT_MODE,
	.ucChipSelect = 0,
	.ucBitsPerWord = SPI_DEFAULT_BITSWIDTH
};

void vSpiMasterTask(void *param)
{
	xSpiDevice_t *dev;
	xSpiMessage_t msg;
	struct SpiInfo *chip = (struct SpiInfo *)param;
	xSpiTransfer_t xfer = {0};
	int count = 0;

	if (chip->ucCmdLen)
		xfer.ucCmdLen = chip->ucCmdLen;

	if (chip->uITxAddrL)
		xfer.pvTxBuf = (void *)chip->uITxAddrL;

	if (chip->uIRxAddrL)
		xfer.pvRxBuf = (void *)chip->uIRxAddrL;

	xfer.uILen = chip->uIDataLen;
	xfer.uIGapSs2Clk = 2;
	xfer.uIOperaMode = SPI_DEFAULT_OPMODE;

	SPI_DEBUG("tx:%p\n", xfer.pvTxBuf);
	SPI_DEBUG("rx:%p\n", xfer.pvRxBuf);
	SPI_DEBUG("CmdLen:%d\n", xfer.ucCmdLen);
	SPI_DEBUG("xferLen:%p\n", xfer.uILen);

	dev = xSpiAddDevice(xSlaveInfo);
	xSpiMessageInit(dev, &msg);
	xSpiMessageAddTail(&msg, &xfer);
	while (count++ < 1)
		xSpiTransmit(dev, &msg);

	xSpiUnRegisterMaster(pxSpiFindMaster(SPI0));
	vTaskDelete(NULL);
}

static void *prvTransferTask(void *data)
{
	struct SpiInfo *chip = (struct SpiInfo *)data;

	xTaskCreate(vSpiMasterTask, "Spisg", configMINIMAL_STACK_SIZE, chip,
			  4, &SpiMasterTaskHandler);
}

void vSpiMboxInit(void)
{
	xInstallRemoteMessageCallbackFeedBack(REE2AO_CHANNEL,
					      MBX_CMD_SPI_DEV,
					      prvTransferTask,
					      1);
}
#endif // SPISG_MBOX_ENABLE

#ifdef SPISG_REG_DUMP
static void xSpisgRegDump(xSpisgPri_t *sgPri)
{
	if (sgPri) {
		SPI_DEBUG("REG_SPI:%x", sgPri->xCfgSpi.uICfg);
		SPI_DEBUG("REG_START:%x", sgPri->xCfgStart.uICfg);
		SPI_DEBUG("REG_BUS:%x", sgPri->xCfgBus.uICfg);
		SPI_DEBUG("REG_TXDL:%x", SPIReadl(sgPri->uIRegBase + SPISG_REG_MEM_TX_ADDR_L));
		SPI_DEBUG("REG_TXDH:%x", SPIReadl(sgPri->uIRegBase + SPISG_REG_MEM_TX_ADDR_H));
		SPI_DEBUG("REG_RXDL:%x", SPIReadl(sgPri->uIRegBase + SPISG_REG_MEM_RX_ADDR_L));
		SPI_DEBUG("REG_RXDH:%x", SPIReadl(sgPri->uIRegBase + SPISG_REG_MEM_RX_ADDR_H));
		SPI_DEBUG("REG_IRQEN:%x", SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_ENABLE));
	}
}
#endif // SPISG_REG_DUMP

#ifndef CONFIG_SPIAO
static xSpiChipSelectConfig_t prvxSpiCsIoCfg[SPI_BUS_MAX] = {
	{{
		{SPI0_PIN_CS, PIN_FUNC2},
		{SPI0_PIN_CS1, PIN_FUNC2},
		{SPI0_PIN_CS2, PIN_FUNC2}}},
	{{
		{SPI1_PIN_CS, PIN_FUNC3},
		{SPI1_PIN_CS1, PIN_FUNC3},
		{SPI1_PIN_CS2, PIN_FUNC3}}}
};

static xSpiBusIoConfig_t prvxSpisgIoCfg[SPI_BUS_MAX] = {
	{{
		// {SPI0_PIN_CS, PIN_FUNC2},
		{SPI0_PIN_CS, -1},
		{SPI0_PIN_CLK, PIN_FUNC2},
		{SPI0_PIN_MOSI_DQ0, PIN_FUNC2},
		{SPI0_PIN_MISO_DQ1, PIN_FUNC2},
		{SPI0_PIN_WP_DQ2, -1},
		{SPI0_PIN_HOLD_DQ3, -1}}},
	{{
		// {SPI1_PIN_CS, PIN_FUNC3},
		{SPI1_PIN_CS, -1},
		{SPI1_PIN_CLK, PIN_FUNC3},
		{SPI1_PIN_MOSI_DQ0, PIN_FUNC3},
		{SPI1_PIN_MISO_DQ1, PIN_FUNC3},
		{SPI1_PIN_WP_DQ2, -1},
		{SPI1_PIN_HOLD_DQ3, -1}}}
};

/**
 * @description: spi pin initial
 * @return {*}
 * @param {SpiMaster_t} xMasterId:enum SPI0, SPI1
 */
static void vSpisgPinInit(xSpiMaster_t xMasterId)
{
	uint8_t i;

	for (i = 0; i < SPISG_PINS_NUM; i++) {
		if (prvxSpisgIoCfg[xMasterId].iocfg[i].ucFuncNum != -1)
			xPinmuxSet(prvxSpisgIoCfg[xMasterId].iocfg[i].usIoNum,
				prvxSpisgIoCfg[xMasterId].iocfg[i].ucFuncNum);
	}
}

/**
 * @description:Enable Sclk's parent clk and sys clk(clk81)
 * @return {*}
 * @param {SpiMaster_t} xMasterId:enum SPI0, SPI1
 */
static void xSpisgParentClkInit(xSpiMaster_t xMasterId)
{
	uint32_t val = 0;

	switch (xMasterId) {
	case SPI0:
		val |= BIT(SPISG0_EN) |
		(SPISG0_DEFAULT_PARENT << SPISG0_PARENT_SHIFT) |
		((SPISG_DEFAULT_PDIV - 1) << SPISG0_DIV_SHIFT);
		SPIUpdateBits(CLKCTRL_SPICC_CLK_CTRL, SPISG0_PCLK_MASK, val);
		SPISetBit(CLKCTRL_SYS_CLK_EN0_REG1, BIT(SPISG0_SYS81_CLK_EN_BIT));
		break;
	case SPI1:
		val |= BIT(SPISG1_EN) |
		(SPISG1_DEFAULT_PARENT << SPISG1_PARENT_SHIFT) |
		((SPISG_DEFAULT_PDIV - 1) << SPISG1_DIV_SHIFT);
		SPIUpdateBits(CLKCTRL_SPICC_CLK_CTRL, SPISG1_PCLK_MASK, val);
		SPISetBit(CLKCTRL_SYS_CLK_EN0_REG1, BIT(SPISG1_SYS81_CLK_EN_BIT));
		break;
	default:
		break;
	}
}
#endif

static void vSpisg0IrqHandler(void)
{
	xSpiController_t *xMaster;
	xSpisgPri_t *sgPri;
	BaseType_t reschedule = pdFALSE;

	xMaster = pxSpiFindMaster(SPI0);
	if (!xMaster)
		return;

	sgPri = pvSpiMasterGetDevData(xMaster);
#ifdef SPISG_REG_DUMP
	SPI_DEBUG("STS:%x", SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS));
#endif // SPISG_REG_DUMP
	if (SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS) & IRQ_STS_SPI_CMD_DONE) {
		SPIWritel(IRQ_STS_SPI_CMD_DONE, sgPri->uIRegBase + SPISG_REG_IRQ_STS);
		SPIClrBit(sgPri->uIRegBase + SPISG_REG_IRQ_ENABLE, IRQ_STS_SPI_CMD_DONE);
		xSemaphoreGiveFromISR(xMaster->xSemaphore, &reschedule);
		portYIELD_FROM_ISR(reschedule);
	} else {
		SPI_DEBUG("STS:%x", SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS));
		xSemaphoreGiveFromISR(xMaster->xSemaphore, &reschedule);
		portYIELD_FROM_ISR(reschedule);
	}
}

static void vSpisg1IrqHandler(void)
{
	xSpiController_t *xMaster;
	xSpisgPri_t *sgPri;
	BaseType_t reschedule = pdFALSE;

	xMaster = pxSpiFindMaster(SPI1);
	if (!xMaster)
		return;

	sgPri = pvSpiMasterGetDevData(xMaster);

#ifdef SPISG_REG_DUMP
	SPI_DEBUG("STS:%x", SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS));
#endif // SPISG_REG_DUMP
	if (SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS) & IRQ_STS_SPI_CMD_DONE) {
		SPIWritel(IRQ_STS_SPI_CMD_DONE, sgPri->uIRegBase + SPISG_REG_IRQ_STS);
		SPIClrBit(sgPri->uIRegBase + SPISG_REG_IRQ_ENABLE, IRQ_STS_SPI_CMD_DONE);
		xSemaphoreGiveFromISR(xMaster->xSemaphore, &reschedule);
		portYIELD_FROM_ISR(reschedule);
	} else {
		SPI_DEBUG("STS:%x", SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS));
		xSemaphoreGiveFromISR(xMaster->xSemaphore, &reschedule);
		portYIELD_FROM_ISR(reschedule);
	}
}

#ifdef CONFIG_SPIAO
static void vSpisg2IrqHandler(void)
{
	xSpiController_t *xMaster;
	xSpisgPri_t *sgPri;
	BaseType_t reschedule = pdFALSE;

	xMaster = pxSpiFindMaster(SPI2);
	if (!xMaster)
		return;

	sgPri = pvSpiMasterGetDevData(xMaster);

#ifdef SPISG_REG_DUMP
	SPI_DEBUG("STS:%x", SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS));
#endif // SPISG_REG_DUMP
	if (SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS) & IRQ_STS_SPI_CMD_DONE) {
		SPIWritel(IRQ_STS_SPI_CMD_DONE, sgPri->uIRegBase + SPISG_REG_IRQ_STS);
		SPIClrBit(sgPri->uIRegBase + SPISG_REG_IRQ_ENABLE, IRQ_STS_SPI_CMD_DONE);
		xSemaphoreGiveFromISR(xMaster->xSemaphore, &reschedule);
		portYIELD_FROM_ISR(reschedule);
	} else {
		SPI_DEBUG("STS:%x", SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS));
		xSemaphoreGiveFromISR(xMaster->xSemaphore, &reschedule);
		portYIELD_FROM_ISR(reschedule);
	}
}
#endif

static void xSpisgIrqInit(xSpiMaster_t xMasterId)
{
	switch (xMasterId) {
	case SPI0:
		RegisterIrq(SPI0_IRQ_NUM, SPI_IRQ_PRIORITY,
			vSpisg0IrqHandler);
		EnableIrq(SPI0_IRQ_NUM);
		break;
	case SPI1:
		RegisterIrq(SPI1_IRQ_NUM, SPI_IRQ_PRIORITY,
			vSpisg1IrqHandler);
		EnableIrq(SPI1_IRQ_NUM);
		break;
#ifdef CONFIG_SPIAO
	case SPI2:
		RegisterIrq(SPI2_IRQ_NUM, SPI_IRQ_PRIORITY,
			vSpisg2IrqHandler);
		EnableIrq(SPI2_IRQ_NUM);
		break;
#endif
	default:
		break;
	}
}

static void vSpisgSetMode(xSpiDevice_t *xSpiDev,
		uint32_t uIMode, BaseType_t force)
{
	xSpiController_t *xMaster;
	xSpisgPri_t *sgPri;
	uint32_t uITmpMode;

	uITmpMode = uIMode & SPI_MODE_MASK;
	if ((uITmpMode == xSpiDev->uIMode && !force) | !uIMode)
		return;

	xMaster = xSpiDev->pxController;
	if (!xMaster)
		return;

	sgPri = pvSpiMasterGetDevData(xMaster);

	if (uITmpMode & SPI_CPOL)
		sgPri->xCfgBus.xCfg_b.uICpol = 1;
	if (uITmpMode & SPI_CPHA)
		sgPri->xCfgBus.xCfg_b.uICpha = 1;
#ifndef CONFIG_SPIAO
	if (uITmpMode & SPI_LITTLE_ENDIAN)
		sgPri->xCfgBus.xCfg_b.uILittleEndianEn = 1;
#endif

	switch (uITmpMode & SPI_LINE_MASK) {
	case SPI_TX_DUAL:
	case SPI_RX_DUAL:
		sgPri->xCfgBus.xCfg_b.uILane = 1;
		break;
	case SPI_TX_QUAD:
	case SPI_RX_QUAD:
		sgPri->xCfgBus.xCfg_b.uILane = 2;
		break;
	default:
		uITmpMode &= ~SPI_LINE_MASK;
		break;
	}

	xSpiDev->uIMode = uITmpMode;
}

static void vSpisgSetSpeed(xSpiDevice_t *xSpiDev,
		uint32_t uISpeedHz, BaseType_t force)
{
	xSpiController_t *xMaster;
	xSpisgPri_t *sgPri;
	uint8_t ucSclkDiv;

	if (!uISpeedHz | (xSpiDev->uIMaxSpeedHz == uISpeedHz && !force))
		return;

	xMaster = xSpiDev->pxController;
	if (!xMaster)
		return;

	sgPri = pvSpiMasterGetDevData(xMaster);

	if (uISpeedHz < SPISG_MIN_SPEED_HZ)
		uISpeedHz = SPISG_MIN_SPEED_HZ;
	else if (uISpeedHz > SPISG_MAX_SPEED_HZ)
		uISpeedHz = SPISG_MAX_SPEED_HZ;

	ucSclkDiv = DIV_ROUND_DOWN(SPISG_DEFAULT_PARENT_RATE, uISpeedHz);
	sgPri->uIactualSpeedHz = SPISG_DEFAULT_PARENT_RATE / ucSclkDiv;
	sgPri->xCfgBus.xCfg_b.uIClkDiv = ucSclkDiv;

	xSpiDev->uIMaxSpeedHz = uISpeedHz;
}

#ifndef CONFIG_SPIAO
static void vSpisgSetWidth(xSpiDevice_t *xSpiDev,
		uint8_t ucBitsPerWord, BaseType_t force)
{
	xSpiController_t *xMaster;
	xSpisgPri_t *sgPri;
	uint8_t ucTmp0;

	if ((xSpiDev->ucBitsPerWord == ucBitsPerWord && !force) | !ucBitsPerWord)
		return;

	xMaster = xSpiDev->pxController;
	sgPri = pvSpiMasterGetDevData(xMaster);
	ucTmp0 = ucBitsPerWord;

	if (IsValidBitsWidth(ucTmp0)) {
		sgPri->xCfgStart.xCfg_b.uIBlockSize =
			(ucTmp0 / SPI_DEFAULT_BITSWIDTH);
	} else {
		ucTmp0 = SPI_DEFAULT_BITSWIDTH;
		sgPri->xCfgStart.xCfg_b.uIBlockSize = 1;
	}

	if (ucTmp0 == 64)
		sgPri->xCfgStart.xCfg_b.uIBlockSize = 0;

	xSpiDev->ucBitsPerWord = ucTmp0;
}
#endif

static void vSpisgSetup(xSpiDevice_t *xSpiDev)
{
	xSpiController_t *xMaster;
	xSpisgPri_t *sgPri;

	xMaster = xSpiDev->pxController;
	if (!xMaster)
		return;

	sgPri = pvSpiMasterGetDevData(xMaster);
	sgPri->xCfgSpi.xCfg_b.uISs = xSpiDev->ucChipSelect;

	vSpisgSetMode(xSpiDev, xSpiDev->uIMode, pdTRUE);
	vSpisgSetSpeed(xSpiDev, xSpiDev->uIMaxSpeedHz, pdTRUE);
#ifndef CONFIG_SPIAO
	vSpisgSetWidth(xSpiDev, xSpiDev->ucBitsPerWord, pdTRUE);
#endif
}

static BaseType_t uISpisgTransferOneMessage(xSpiDevice_t *pxSpiDev,
		xSpiMessage_t *mesg)
{
	xSpiController_t *pxSpiMaster;
	xSpiTransfer_t *pxTransfer;
	BaseType_t xRet = pdFALSE;
	UBaseType_t i = 0;

	pxSpiMaster = pxSpiDev->pxController;
	SPI_CHECK(pxSpiMaster, "invalid master", pdFALSE);

	while (i++ < listCURRENT_LIST_LENGTH(&mesg->xTransferList)) {
		listGET_OWNER_OF_NEXT_ENTRY(pxTransfer, &mesg->xTransferList);
		SPI_CHECK(pxTransfer, "no transfer in message", pdFALSE);
		xRet = xSemaphoreTake(pxSpiMaster->xIoMuex, portMAX_DELAY);
		SPI_CHECK((xRet == pdTRUE), "get mutex failed", pdFALSE);
		xRet = pxSpiMaster->transfer_one(pxSpiDev, pxTransfer);
		if (xRet != pdTRUE) {
			xSemaphoreGive(pxSpiMaster->xIoMuex);
			xRet = pdFALSE;
			SPI_DEBUG("SPI transfer failed: %d\n", (int)xRet);
			goto out;
		} else {
			xSemaphoreGive(pxSpiMaster->xIoMuex);
		}
		mesg->uIActualLength += pxTransfer->uILen;
	}

out:
	return xRet;
}

static void vSpisgSetOpMode(xSpisgPri_t *sgPri, xSpiTransfer_t *pxTransfer)
{
	switch (pxTransfer->uIOperaMode) {
	case START_OPERA_MODE_WR_CMD:
	case START_OPERA_MODE_RD_STS:
		if (pxTransfer->uIOperaMode == START_OPERA_MODE_WR_CMD) {
			sgPri->xCfgStart.xCfg_b.uIOpMode = START_OPERA_MODE_WR_CMD;
		} else {
			sgPri->xCfgStart.xCfg_b.uIOpMode = START_OPERA_MODE_RD_STS;
			sgPri->xCfgBus.xCfg_b.uIReadTurnAround = pxTransfer->uIReadTurnAround;
		}
		sgPri->xCfgStart.xCfg_b.uIDorC = pxTransfer->uIDC;
		sgPri->xCfgBus.xCfg_b.uIDcMode = pxTransfer->uIDcMode;
		if (!pxTransfer->uIDcMode)
			sgPri->xCfgBus.xCfg_b.uIHalfDuplexEn = pxTransfer->uIHalfDuplex;
		break;
	case START_OPERA_MODE_WR:
		sgPri->xCfgStart.xCfg_b.uIOpMode = START_OPERA_MODE_WR;
		break;
	case START_OPERA_MODE_RD:
		sgPri->xCfgStart.xCfg_b.uIOpMode = START_OPERA_MODE_RD;
		break;
	default:
		SPI_DEBUG("Invalid op code");
		break;
	}
}

#ifndef CONFIG_SPIAO
static void vSpisgCsSetUpGap(xSpisgPri_t *sgPri, xSpiTransfer_t *pxTransfer)
{
	if (pxTransfer->uIGapSs2Clk > 0)
		sgPri->xCfgBus.xCfg_b.uISsLeadingGap = pxTransfer->uIGapSs2Clk;
	else
		sgPri->xCfgBus.xCfg_b.uISsLeadingGap = SPISG_DEFAULT_CS2CLK_GAP;
}
#endif

static void vSpisgXferSettings(xSpiDevice_t *pSpiDev, xSpiTransfer_t *pxTransfer)
{
	xSpiController_t *pxSpiMaster = pSpiDev->pxController;
	xSpisgPri_t *sgPri;

	if (!pxSpiMaster)
		return;

	sgPri = pvSpiMasterGetDevData(pxSpiMaster);

	if (pxTransfer->ucTxAdj | pxTransfer->ucRxAdj) {
		sgPri->xCfgBus.xCfg_b.uIRxTuning = pxTransfer->ucRxAdj;
		sgPri->xCfgBus.xCfg_b.uITxTuning = pxTransfer->ucTxAdj;
	}

	vSpisgSetOpMode(sgPri, pxTransfer);
#ifndef CONFIG_SPIAO
	vSpisgCsSetUpGap(sgPri, pxTransfer);
#else
#define DecElseDefault(_v, _defv) ((_v) ? ((_v) - 1) : (_defv))
	sgPri->xCfgSpi.xCfg_b.uIWordGap = DecElseDefault(pxTransfer->uIWordGap, 1);
	sgPri->xCfgSpi.xCfg_b.uIMosiIdleLevel = DecElseDefault(pxTransfer->uIMosiIdleLevel, 0);
	sgPri->xCfgSpi.xCfg_b.uICsHold = DecElseDefault(pxTransfer->uICsHold, 10);
	sgPri->xCfgSpi.xCfg_b.uICsSetup = DecElseDefault(pxTransfer->uICsSetup, 5);
#endif
}

#ifdef CONFIG_SPIAO
static inline void vSpisgPending(xSpisgPri_t *sgPri, uint32_t irq_mask)
{
	SPIWritel(sgPri->xCfgSpi.uICfg, sgPri->uIRegBase + SPISG_REG_CFG_SPI);
	SPIWritel(sgPri->xCfgBus.uICfg, sgPri->uIRegBase + SPISG_REG_CFG_BUS);
	SPIWritel(irq_mask, sgPri->uIRegBase + SPISG_REG_IRQ_ENABLE);
	sgPri->xCfgStart.xCfg_b.uIPending = 1;
	SPIWritel(sgPri->xCfgStart.uICfg, sgPri->uIRegBase + SPISG_REG_CFG_START);
}

#ifdef CONFIG_SPIAO_POLLING_TEST
static BaseType_t xSpisgFifoWaitPhyDone(xSpisgPri_t *sgPri, TickType_t xTimeout)
{
	uint32_t sts;

	if (xTimeout != portMAX_DELAY)
		xTimeout += xTaskGetTickCount();
	while ((xTimeout == portMAX_DELAY) || (xTaskGetTickCount() < xTimeout)) {
		sts = SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS);
		if (sts & IRQ_STS_SPI_CMD_DONE)
			return pdTRUE;
	}

	return pdFALSE;
}
#endif

static int32_t xSpisgFifoTx(xSpisgPri_t *sgPri, uint8_t *ucTxBuf, uint32_t xLen)
{
	uint32_t xBurstMax = (xLen < sgPri->uIFifoSize) ? xLen : sgPri->uIFifoSize;
	uint32_t xBurstLen = 0;
	uint32_t uITxFifo;

	if (!ucTxBuf)
		return xBurstMax;

	while (xBurstLen < xBurstMax) {
		uITxFifo = SPIReadl(sgPri->uIRegBase + SPISG_REG_TX_FIFO);
		if (uITxFifo & TX_FIFO_FULL)
			break;

		uITxFifo &= ~TX_FIFO_DATA;
		uITxFifo |= *ucTxBuf++;
		SPIWritel(uITxFifo, sgPri->uIRegBase + SPISG_REG_TX_FIFO);
		xBurstLen++;
	}

	return xBurstLen;
}

static int xSpisgFifoRx(xSpisgPri_t *sgPri, uint8_t *ucRxBuf, int xLen)
{
	int32_t xBurstLen = 0;
	uint32_t uIRxFifo;

	if (!ucRxBuf)
		return xLen;

	while (xBurstLen < xLen) {
		uIRxFifo = SPIReadl(sgPri->uIRegBase + SPISG_REG_RX_FIFO);
		if (uIRxFifo & RX_FIFO_EMPTY)
			break;

		*ucRxBuf++ = uIRxFifo & RX_FIFO_DATA;
		xBurstLen++;
	}

	return xBurstLen;
}

static uint32_t uISpisgFifoTransferOne(xSpiDevice_t *pSpiDev,
		xSpiTransfer_t *pxTransfer)
{
	xSpiController_t *pxSpiMaster = pSpiDev->pxController;
	TickType_t xTimeout;
	xSpisgPri_t *sgPri;
	BaseType_t xRet = pdFALSE;
	uint8_t *ucTxBuf = (uint8_t *)pxTransfer->pvTxBuf;
	uint8_t *ucRxBuf = (uint8_t *)pxTransfer->pvRxBuf;
	uint32_t uICfgReady;
	uint32_t xTxLen = pxTransfer->uILen;
	uint32_t xRxLen = xTxLen;
	uint32_t xTxBurstLen, xRxBurstLen;

	SPI_CHECK(pxSpiMaster, "invalid master", pdFALSE);
	SPI_CHECK(!(!ucTxBuf && !ucRxBuf), "RX/TX must fill one at least", pdFALSE);
	vSpisgSetMode(pSpiDev, pxTransfer->uImode, pdFALSE);
	vSpisgSetSpeed(pSpiDev, pxTransfer->uISpeedHz, pdFALSE);

	sgPri = pvSpiMasterGetDevData(pxSpiMaster);
	vSpisgXferSettings(pSpiDev, pxTransfer);

	xTimeout = xTaskGetTickCount() + pdMS_TO_TICKS(200);
	while ((SPIReadl(sgPri->uIRegBase + SPISG_REG_CFG_READY) & SPI_READY) != SPI_READY) {
		if (xTaskGetTickCount() > xTimeout) {
			SPI_DEBUG("failed to own SPISG\n");
			return pdFALSE;
		}
	}

	uICfgReady = SPIReadl(sgPri->uIRegBase + SPISG_REG_CFG_READY);
	uICfgReady &= ~(B_JOIN_TX | B_JOIN_RX);
	sgPri->uIFifoSize = SPISG_FIFO_SIZE;
	if (!ucTxBuf && (xRxLen > SPISG_FIFO_SIZE)) {
		uICfgReady |= B_JOIN_RX;
		sgPri->uIFifoSize = SPISG_FIFO_SIZE * 2;
	} else if (!ucRxBuf && (xTxLen > SPISG_FIFO_SIZE)) {
		uICfgReady |= B_JOIN_TX;
		sgPri->uIFifoSize = SPISG_FIFO_SIZE * 2;
	}
	SPIWritel(uICfgReady, sgPri->uIRegBase + SPISG_REG_CFG_READY);

	sgPri->xCfgStart.xCfg_b.uIOpMode = ucRxBuf ? START_OPERA_MODE_RD : START_OPERA_MODE_WR;
	sgPri->xCfgStart.xCfg_b.uITxDataMode = ucTxBuf ? START_TXRX_MODE_PIO : START_TXRX_MODE_NONE;
	sgPri->xCfgStart.xCfg_b.uIRxDataMode = ucRxBuf ? START_TXRX_MODE_PIO : START_TXRX_MODE_NONE;
	sgPri->xCfgStart.xCfg_b.uIPending = 0;
	SPIWritel(sgPri->xCfgStart.uICfg, sgPri->uIRegBase + SPISG_REG_CFG_START);
	SPIWritel(sgPri->xCfgSpi.uICfg, sgPri->uIRegBase + SPISG_REG_CFG_SPI);
	SPIWritel(sgPri->xCfgBus.uICfg, sgPri->uIRegBase + SPISG_REG_CFG_BUS);
	SPIWritel(0, sgPri->uIRegBase + SPISG_REG_TX_RD_ADDR);
	SPIWritel(0, sgPri->uIRegBase + SPISG_REG_TX_WR_ADDR);
	SPIWritel(0, sgPri->uIRegBase + SPISG_REG_RX_RD_ADDR);
	SPIWritel(0, sgPri->uIRegBase + SPISG_REG_RX_WR_ADDR);

	xTimeout = pxSpiMaster->xIsSlave ? portMAX_DELAY : pdMS_TO_TICKS(200);
	while (xTxLen || xRxLen) {
		xTxBurstLen = xSpisgFifoTx(sgPri, ucTxBuf, xTxLen);
		xTxLen -= xTxBurstLen;
		if (ucTxBuf)
			ucTxBuf += xTxBurstLen;

		sgPri->xCfgBus.xCfg_b.uIKeepSs = xTxLen ? 1 : pxTransfer->uIKeepSs;
		sgPri->xCfgStart.xCfg_b.uIBlockNum = xTxBurstLen;
#ifdef CONFIG_SPIAO_POLLING_TEST
		vSpisgPending(sgPri, 0);
		xRet = xSpisgFifoWaitPhyDone(sgPri, xTimeout);
#else
		vSpisgPending(sgPri, IRQ_STS_SPI_CMD_DONE);
		xRet = xSemaphoreTake(pxSpiMaster->xSemaphore, xTimeout);
#endif
		if (xRet == pdFALSE)
			break;

		xRxBurstLen = xSpisgFifoRx(sgPri, ucRxBuf, xRxLen);
		xRxLen -= xRxBurstLen;
		if (ucRxBuf)
			ucRxBuf += xRxBurstLen;
	}

	SPIWritel(SPIReadl(sgPri->uIRegBase + SPISG_REG_CFG_READY) | SPI_READY,
			sgPri->uIRegBase + SPISG_REG_CFG_READY);
	xRet = (xTxLen || xRxLen) ? pdFALSE : pdTRUE;

	return xRet;
}

#else /* else of CONFIG_SPIAO */

static uint32_t uISpisgTransferOne(xSpiDevice_t *pSpiDev,
		xSpiTransfer_t *pxTransfer)
{
	xSpiController_t *pxSpiMaster = pSpiDev->pxController;
	xSpiTransfer_t *pxXfer = pxTransfer;
	TickType_t xTimeout;
	TickType_t xStartTick;
	xSpisgPri_t *sgPri;
	BaseType_t xRet = pdFALSE;
	uint8_t *ucTxBuf = (uint8_t *)pxTransfer->pvTxBuf;
	uint8_t *ucRxBuf = (uint8_t *)pxTransfer->pvRxBuf;
	uint32_t uITmpLen;
	uint32_t uIBlockLen, uITmpVar, uITmpVar1;
	uint8_t ucTmpOpMode, ucTmpCmdLen = 0;
	uint8_t ucTmpVar = 0;
	uint8_t ucTCmdFlag = 0;
	uint8_t ucBytesPerWord = 0;

	SPI_CHECK(!(!ucTxBuf && !ucRxBuf), "RX/TX must fill one at least", pdFALSE);
	SPI_CHECK(!((pxTransfer->uILen * 8) % pSpiDev->ucBitsPerWord),
		"TransferSize must be Align with BitsPerWord", pdFALSE);
	vSpisgSetMode(pSpiDev, pxXfer->uImode, pdFALSE);
	vSpisgSetSpeed(pSpiDev, pxXfer->uISpeedHz, pdFALSE);
	vSpisgSetWidth(pSpiDev, pxXfer->ucBitsPerWord, pdFALSE);

	sgPri = pvSpiMasterGetDevData(pxSpiMaster);
	vSpisgXferSettings(pSpiDev, pxTransfer);

	xTimeout = pdMS_TO_TICKS(200);
	xStartTick = xTaskGetTickCount();
	while ((SPIReadl(sgPri->uIRegBase + SPISG_REG_CFG_READY) & SPI_READY) != SPI_READY) {
		if (xTaskGetTickCount() - xStartTick >= xTimeout) {
			SPI_DEBUG("failed to own SPISG\n");
			return pdFALSE;
		}
	}

	ucTmpCmdLen = pxTransfer->ucCmdLen;

	if (pxTransfer->ucDisableDma) {
		ucBytesPerWord = pSpiDev->ucBitsPerWord / 8;
		uITmpLen = pxTransfer->uILen / ucBytesPerWord;
		sgPri->xCfgStart.xCfg_b.uIBlockNum = 1;

		switch (pxTransfer->uIOperaMode) {
		case START_OPERA_MODE_WR_CMD:
			if (pxTransfer->pvTxBuf)
				sgPri->xCfgStart.xCfg_b.uITxDataMode = START_TXRX_MODE_PIO;
			break;
		case START_OPERA_MODE_RD_STS:
		case START_OPERA_MODE_WR:
		case START_OPERA_MODE_RD:
			if (pxTransfer->pvTxBuf)
				sgPri->xCfgStart.xCfg_b.uITxDataMode = START_TXRX_MODE_PIO;
			if (pxTransfer->pvRxBuf)
				sgPri->xCfgStart.xCfg_b.uIRxDataMode = START_TXRX_MODE_PIO;
			break;
		default:
			break;
		}

		while (uITmpLen > 0) {
			if (pxTransfer->pvTxBuf) {
				if (ucTmpCmdLen) {
					ucTCmdFlag = 1;
					ucTmpVar = sgPri->xCfgStart.xCfg_b.uIBlockSize;
					uITmpVar1 = sgPri->xCfgBus.xCfg_b.uILane;
					ucTmpOpMode = sgPri->xCfgStart.xCfg_b.uIOpMode;
					sgPri->xCfgStart.xCfg_b.uIBlockSize = 1;
					sgPri->xCfgBus.xCfg_b.uILane = 0;
					sgPri->xCfgStart.xCfg_b.uIOpMode = START_OPERA_MODE_WR_CMD;
					sgPri->xCfgStart.xCfg_b.uIBlockNum = ucTmpCmdLen;

					if (ucTmpCmdLen <= 4) {
						memcpy(&uITmpVar, ucTxBuf, ucTmpCmdLen);
						SPIWritel(uITmpVar, sgPri->uIRegBase +
							SPISG_REG_PIO_TX_DATA_L);
					} else {
						memcpy(&uITmpVar, ucTxBuf, 4);
						SPIWritel(uITmpVar, sgPri->uIRegBase +
							SPISG_REG_PIO_TX_DATA_L);
						ucTxBuf += 4;
						memcpy(&uITmpVar, ucTxBuf, ucTmpCmdLen - 4);
						SPIWritel(uITmpVar, sgPri->uIRegBase +
							SPISG_REG_PIO_TX_DATA_H);
					}

					sgPri->xCfgBus.xCfg_b.uIKeepSs = 1;
					SPIWritel(0, sgPri->uIRegBase + SPISG_REG_IRQ_ENABLE);
					SPIWritel(sgPri->xCfgBus.uICfg, sgPri->uIRegBase +
						SPISG_REG_CFG_BUS);
					SPIWritel(sgPri->xCfgSpi.uICfg, sgPri->uIRegBase +
						SPISG_REG_CFG_SPI);
#ifdef SPISG_REG_DUMP
					xSpisgRegDump(sgPri);
#endif // SPISG_REG_DUMP
					SPIWritel(sgPri->xCfgStart.uICfg | START_PENDING,
						sgPri->uIRegBase + SPISG_REG_CFG_START);

				xTimeout = pdMS_TO_TICKS(200);
				xStartTick = xTaskGetTickCount();
				while (!(SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS) &
					IRQ_STS_SPI_CMD_DONE)) {
					if (xTaskGetTickCount() - xStartTick >= xTimeout) {
						SPI_DEBUG("transfer timeout!\n");
						return pdFALSE;
					}
				}

					SPIWritel(SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS),
						sgPri->uIRegBase + SPISG_REG_IRQ_STS);
					SPIWritel(0, sgPri->uIRegBase + SPISG_REG_PIO_TX_DATA_L);
					ucTmpCmdLen = 0;
					sgPri->xCfgStart.xCfg_b.uIOpMode = ucTmpOpMode;
					sgPri->xCfgStart.xCfg_b.uITxDataMode = START_TXRX_MODE_NONE;
					sgPri->xCfgStart.xCfg_b.uIBlockSize = ucTmpVar;
					sgPri->xCfgBus.xCfg_b.uILane = uITmpVar1;
					sgPri->xCfgStart.xCfg_b.uIBlockNum = 1;
					sgPri->xCfgBus.xCfg_b.uIKeepSs = 0;
				} else if (!ucTCmdFlag) {
					if (ucBytesPerWord <= 4) {
						memcpy(&uITmpVar, ucTxBuf, ucBytesPerWord);
						SPIWritel(uITmpVar, sgPri->uIRegBase +
							SPISG_REG_PIO_TX_DATA_L);
						ucTxBuf += ucBytesPerWord;
					} else {
						memcpy(&uITmpVar, ucTxBuf, 4);
						SPIWritel(uITmpVar, sgPri->uIRegBase +
							SPISG_REG_PIO_TX_DATA_L);
						ucTxBuf += 4;
						memcpy(&uITmpVar, ucTxBuf, ucBytesPerWord - 4);
						SPIWritel(uITmpVar, sgPri->uIRegBase +
							SPISG_REG_PIO_TX_DATA_H);
						ucTxBuf += (ucBytesPerWord - 4);
					}
				}
			}

			sgPri->xCfgBus.xCfg_b.uIKeepSs = (uITmpLen == 1) ? 0 : 1;
			SPIWritel(0, sgPri->uIRegBase + SPISG_REG_IRQ_ENABLE);
			SPIWritel(sgPri->xCfgBus.uICfg, sgPri->uIRegBase + SPISG_REG_CFG_BUS);
			SPIWritel(sgPri->xCfgSpi.uICfg, sgPri->uIRegBase + SPISG_REG_CFG_SPI);
#ifdef SPISG_REG_DUMP
			xSpisgRegDump(sgPri);
#endif // SPISG_REG_DUMP
			SPIWritel(sgPri->xCfgStart.uICfg | START_PENDING,
				sgPri->uIRegBase + SPISG_REG_CFG_START);

			xTimeout = pdMS_TO_TICKS(200);
			xStartTick = xTaskGetTickCount();
			while (!(SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS) &
				IRQ_STS_SPI_CMD_DONE)) {
				if (xTaskGetTickCount() - xStartTick >= xTimeout) {
					SPI_DEBUG("transfer timeout!\n");
					return pdFALSE;
				}
			}

			if (pxTransfer->pvRxBuf) {
				if (ucBytesPerWord <= 4) {
					uITmpVar = SPIReadl(sgPri->uIRegBase +
							SPISG_REG_PIO_RX_DATA_L);
					memcpy(ucRxBuf, &uITmpVar, ucBytesPerWord);
					ucRxBuf += ucBytesPerWord;
				} else {
					uITmpVar = SPIReadl(sgPri->uIRegBase +
							SPISG_REG_PIO_RX_DATA_L);
					memcpy(ucRxBuf, &uITmpVar, 4);
					ucRxBuf += 4;
					uITmpVar = SPIReadl(sgPri->uIRegBase +
							SPISG_REG_PIO_RX_DATA_H);
					memcpy(ucRxBuf, &uITmpVar, ucBytesPerWord - 4);
					ucRxBuf += (ucBytesPerWord - 4);
				}
			}
			SPIWritel(SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS),
				sgPri->uIRegBase + SPISG_REG_IRQ_STS);
			uITmpLen--;
		}

		SPIWritel(1, sgPri->uIRegBase + SPISG_REG_CFG_READY);
		xRet = pdTRUE;
	} else {
		uIBlockLen = pxTransfer->uILen * 8 / pSpiDev->ucBitsPerWord;
		SPI_CHECK(!(sgPri->xCfgStart.xCfg_b.uIBlockNum > (START_BLOCK_LEN + 1)),
			"Transfer Length over size", pdFALSE);

		if (uIBlockLen == START_BLOCK_LEN + 1)
			sgPri->xCfgStart.xCfg_b.uIBlockNum = 0;
		else
			sgPri->xCfgStart.xCfg_b.uIBlockNum = uIBlockLen;

		uIBlockLen = sgPri->xCfgStart.xCfg_b.uIBlockNum;
		if (pxTransfer->pvTxBuf) {
			if (ucTmpCmdLen) {
				ucTmpVar = sgPri->xCfgStart.xCfg_b.uIBlockSize;
				uITmpVar1 = sgPri->xCfgBus.xCfg_b.uILane;
				ucTmpOpMode = sgPri->xCfgStart.xCfg_b.uIOpMode;
				sgPri->xCfgStart.xCfg_b.uIBlockSize = 1;
				sgPri->xCfgBus.xCfg_b.uILane = 0;
				sgPri->xCfgStart.xCfg_b.uIOpMode = START_OPERA_MODE_WR_CMD;
				sgPri->xCfgStart.xCfg_b.uIBlockNum = ucTmpCmdLen;

				sgPri->xCfgBus.xCfg_b.uIKeepSs = 1;
				SPIWritel((uint32_t) pxTransfer->pvTxBuf, sgPri->uIRegBase +
					SPISG_REG_MEM_TX_ADDR_L);
				SPIWritel(0, sgPri->uIRegBase + SPISG_REG_MEM_TX_ADDR_H);
				sgPri->xCfgStart.xCfg_b.uITxDataMode = START_TXRX_MODE_MEM;
				SPIWritel(0, sgPri->uIRegBase + SPISG_REG_IRQ_ENABLE);
				SPIWritel(sgPri->xCfgBus.uICfg, sgPri->uIRegBase +
					SPISG_REG_CFG_BUS);
				SPIWritel(sgPri->xCfgSpi.uICfg, sgPri->uIRegBase +
					SPISG_REG_CFG_SPI);
#ifdef SPISG_REG_DUMP
				xSpisgRegDump(sgPri);
#endif // SPISG_REG_DUMP
				SPIWritel(sgPri->xCfgStart.uICfg | START_PENDING,
					sgPri->uIRegBase + SPISG_REG_CFG_START);

				xTimeout = pdMS_TO_TICKS(200);
				xStartTick = xTaskGetTickCount();
				while (!(SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS) &
					IRQ_STS_SPI_CMD_DONE)) {
					if (xTaskGetTickCount() - xStartTick >= xTimeout) {
						SPI_DEBUG("transfer timeout\n");
						return pdFALSE;
					}
				}

				SPIWritel(SPIReadl(sgPri->uIRegBase + SPISG_REG_IRQ_STS),
					sgPri->uIRegBase + SPISG_REG_IRQ_STS);
				ucTmpCmdLen = 0;
				sgPri->xCfgBus.xCfg_b.uIKeepSs = 0;
				sgPri->xCfgStart.xCfg_b.uIOpMode = ucTmpOpMode;
				sgPri->xCfgStart.xCfg_b.uITxDataMode = START_TXRX_MODE_NONE;
				sgPri->xCfgStart.xCfg_b.uIBlockSize = ucTmpVar;
				sgPri->xCfgBus.xCfg_b.uILane = uITmpVar1;
				sgPri->xCfgStart.xCfg_b.uIBlockNum = uIBlockLen;
			} else {
				SPIWritel((uint32_t) pxTransfer->pvTxBuf, sgPri->uIRegBase +
					SPISG_REG_MEM_TX_ADDR_L);
				SPIWritel(0, sgPri->uIRegBase + SPISG_REG_MEM_TX_ADDR_H);
				sgPri->xCfgStart.xCfg_b.uITxDataMode = START_TXRX_MODE_MEM;
			}
		}

		if (pxTransfer->pvRxBuf) {
			SPIWritel((uint32_t) pxTransfer->pvRxBuf, sgPri->uIRegBase +
				SPISG_REG_MEM_RX_ADDR_L);
			SPIWritel(0, sgPri->uIRegBase + SPISG_REG_MEM_RX_ADDR_H);
			sgPri->xCfgStart.xCfg_b.uIRxDataMode = START_TXRX_MODE_MEM;
		}

		SPIWritel(SPI_IRQ_MASK, sgPri->uIRegBase + SPISG_REG_IRQ_ENABLE);
		SPIWritel(sgPri->xCfgBus.uICfg, sgPri->uIRegBase + SPISG_REG_CFG_BUS);
		SPIWritel(sgPri->xCfgSpi.uICfg, sgPri->uIRegBase + SPISG_REG_CFG_SPI);
#ifdef SPISG_REG_DUMP
		xSpisgRegDump(sgPri);
#endif // SPISG_REG_DUMP
		SPIWritel(sgPri->xCfgStart.uICfg | START_PENDING, sgPri->uIRegBase +
			SPISG_REG_CFG_START);

		xRet = xSemaphoreTake(pxSpiMaster->xSemaphore, portMAX_DELAY);
		SPIWritel(1, sgPri->uIRegBase + SPISG_REG_CFG_READY);
	}

	return xRet;
}
#endif /* end of CONFIG_SPIAO */


static BaseType_t prvxSpisgHwInit(xSpiMaster_t xMasterId)
{
	taskENTER_CRITICAL();
#ifndef CONFIG_SPIAO
	vSpisgPinInit(xMasterId);
	xSpisgParentClkInit(xMasterId);
#endif
	xSpisgIrqInit(xMasterId);
	taskEXIT_CRITICAL();

	return pdTRUE;
}

BaseType_t xSpiBusInitialize(xSpiMaster_t xMasterId, BaseType_t xIsSlave)
{
	xSpiController_t *master;
	xSpisgPri_t *sgPri;

	SPI_CHECK(prvIsValidMaster(xMasterId), "invalid SPI bus", pdFALSE);

	taskENTER_CRITICAL();
	if (!xSpiBusClaimed[xMasterId]) {
		xSpiBusClaimed[xMasterId] = pdTRUE;
	} else {
		SPI_DEBUG("Bus:%d already registered", xMasterId);
		return pdFALSE;
	}
	taskEXIT_CRITICAL();

	master = pxSpiAllocMaster(sizeof(xSpisgPri_t));
	SPI_CHECK(master, "error no mem", pdFALSE);

	sgPri = pvSpiMasterGetDevData(master);
	sgPri->pxController = master;
	sgPri->uIRegBase = prvuISpiRegBase[xMasterId];

	master->ucBusNum = xMasterId;
	master->ucChipSelectMask = 0;
	master->uIMinSpeedHz = SPISG_MIN_SPEED_HZ;
	master->uIMaxSpeedHz = SPISG_MAX_SPEED_HZ;
	master->setup = vSpisgSetup;
	master->transfer_one_message = uISpisgTransferOneMessage;
#ifdef CONFIG_SPIAO
	master->transfer_one = uISpisgFifoTransferOne;
#else
	master->transfer_one = uISpisgTransferOne;
#endif
	master->xIsSlave = xIsSlave;
	sgPri->xCfgSpi.xCfg_b.uISlaveEn = xIsSlave;

	vListInitialise(&master->xSlaveList);
	prvxSpisgHwInit(xMasterId);
	xSpiRegisterMaster(master);
#ifdef SPISG_MBOX_ENABLE
	vSpiMboxInit();
#endif // SPISG_MBOX_ENABLE

	printf("spi %s-controller%d@0x%x initialized\n",
			xIsSlave ? "slave" : "master",
			xMasterId, sgPri->uIRegBase);

	return pdTRUE;
}

xSpiDevice_t *xSpiAddDevice(xSpiBoardInfo_t xSlaveInfo)
{
	xSpiController_t *xSpiMaster;
	xSpiDevice_t *xSpiDev;
	xSpiMaster_t xBusId;
	uint8_t ucChipSelect;

	xBusId = xSlaveInfo.xBusNum;
	SPI_CHECK(prvIsValidMaster(xBusId), "invalid BUS Num", NULL);

	xSpiMaster = pxSpiFindMaster(xBusId);
	SPI_CHECK(xSpiMaster, "initial bus first", NULL);

	/* validate chipselect */
	ucChipSelect = xSlaveInfo.ucChipSelect;
	SPI_CHECK(prvIsValidCS(ucChipSelect),
		"invalid chipselect", NULL);
	SPI_CHECK(!(BIT(ucChipSelect) & xSpiMaster->ucChipSelectMask),
		"chipselect already use", NULL);
	xSpiMaster->ucChipSelectMask |= BIT(ucChipSelect);
#ifndef CONFIG_SPIAO
	xPinmuxSet(prvxSpiCsIoCfg[xBusId].iocfg[ucChipSelect].usIoNum,
		prvxSpiCsIoCfg[xBusId].iocfg[ucChipSelect].ucFuncNum);
#endif

	xSpiDev = pxSpiAllocDevice(xSpiMaster);
	SPI_CHECK(xSpiDev, "add spi device failed", NULL);

	xSpiDev->ucChipSelect = ucChipSelect;

	if (xSlaveInfo.uISpeedHz)
		xSpiDev->uIMaxSpeedHz = xSlaveInfo.uISpeedHz;
	else
		xSpiDev->uIMaxSpeedHz = SPI_DEFAULT_SCLK;

	if (xSlaveInfo.ucBitsPerWord)
		xSpiDev->ucBitsPerWord = xSlaveInfo.ucBitsPerWord;
	else
		xSpiDev->ucBitsPerWord = SPI_DEFAULT_BITSWIDTH;

	if (xSlaveInfo.uIMode)
		xSpiDev->uIMode = xSlaveInfo.uIMode & SPI_MODE_MASK;
	else
		xSpiDev->uIMode = SPI_DEFAULT_MODE;

	snprintf(xSpiDev->cName, sizeof(xSpiDev->cName), "%d.%d", xBusId, ucChipSelect);
	if (xSlaveInfo.pvControllerData)
		xSpiDev->pvControllerData = xSlaveInfo.pvControllerData;

	if (xSpiMaster->setup)
		xSpiMaster->setup(xSpiDev);

	printf("spi device %s added\n", xSpiDev->cName);

	return xSpiDev;
}

BaseType_t vSpiRemoveDevice(xSpiDevice_t *xSpiDev)
{
	xSpiController_t *xMaster;
	xSpiDevice_t *xSlave;
	BaseType_t ret = pdFALSE;
	UBaseType_t i = 0;

	SPI_CHECK(xSpiDev, "null device", pdFALSE);
	xMaster = xSpiDev->pxController;
	SPI_CHECK(xMaster, "invalid master", pdFALSE);

	while (i++ < listCURRENT_LIST_LENGTH(&xMaster->xSlaveList)) {
		listGET_OWNER_OF_NEXT_ENTRY(xSlave, &xMaster->xSlaveList);
		if (xSpiDev == xSlave) {
			if (uxListRemove(&xSpiDev->xListItem) == pdFALSE)
				return pdFALSE;
			vPortFree(xSpiDev);
			ret = pdTRUE;
			break;
		}
	}

	return ret;
}
