/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __SPISG_H
#define __SPISG_H

#include "spicore.h"

#ifdef __cplusplus
extern "C" {
#endif

// #define SPISG_MBOX_ENABLE		1
// #define SPISG_REG_DUMP			1
#define SPISG_PINS_NUM          6
#define SPISG_CS_MASK			GENMASK(SPI_MAX_CS_NUM - 1, 0)

#define SPISG_PDIV_MAX          63
#define SPISG_DEFAULT_PDIV      1
#define SPISG0_PCLK_MASK        GENMASK(9, 0)
#define SPISG0_DIV_SHIFT        0
#define SPISG0_DIV_MASK         GENMASK(5, 0)
#define SPISG0_EN               6
#define SPISG0_PARENT_SHIFT     7
#define SPISG0_PARENT_MASK      GENMASK(9, 7)
#define SPISG1_PCLK_MASK        GENMASK(25, 16)
#define SPISG1_DIV_SHIFT        16
#define SPISG1_DIV_MASK         GENMASK(21, 16)
#define SPISG1_EN               22
#define SPISG1_PARENT_SHIFT     23
#define SPISG1_PARENT_MASK      GENMASK(25, 23)

/*  Enum with SPISG Parent Clk */
typedef enum {
	SPISG_PARENT_CLK_SRC_XTAL = 0,    /* SPISG Parent Clk from 24Mhz oscillator */
	SPISG_PARENT_CLK_SRC_SYS,       /* SPISG Parent Clk from 166Mhz sys_clk */
	SPISG_PARENT_CLK_SRC_FDIV4,     /* SPISG Parent Clk from 500Mhz fclk_div4 */
	SPISG_PARENT_CLK_SRC_FDIV3,     /* SPISG Parent Clk from 666Mhz fclk_div3 */
	SPISG_PARENT_CLK_SRC_FDIV2,     /* SPISG Parent Clk from 1Ghz fclk_div2 */
	SPISG_PARENT_CLK_SRC_FDIV5,     /* SPISG Parent Clk from 400Mhz fclk_div5 */
	SPISG_PARENT_CLK_SRC_FDIV7,     /* SPISG Parent Clk from 285.7Mhz fclk_div7 */
	SPISG_PARENT_CLK_SRC_GP1_PLL,   /* SPISG Parent Clk from 3.2Ghz gp1_pll */
} SpiParentClk_t;

#ifdef CONFIG_SPIAO
#define SPISG_DEFAULT_PARENT_RATE       (166666666)
#else
#define SPISG_DEFAULT_PARENT_RATE       (500000000)
#endif
#define SPISG1_SYS81_CLK_EN_BIT         9
#define SPISG0_SYS81_CLK_EN_BIT         10
#define SPISG0_DEFAULT_PARENT           SPISG_PARENT_CLK_SRC_FDIV4
#define SPISG0_DEFAULT_PARENT_RATE      SPISG_DEFAULT_PARENT_RATE
#define SPISG1_DEFAULT_PARENT           SPISG_PARENT_CLK_SRC_FDIV4
#define SPISG1_DEFAULT_PARENT_RATE      SPISG_DEFAULT_PARENT_RATE
#define SPISG_MIN_SPEED_HZ              (2000000)
#define SPISG_MAX_SPEED_HZ              (83000000)

#define	SPISG_DEFAULT_CS2CLK_GAP	2

/* Register Offsets */
#define SPISG_REG_CFG_READY		    0x00
#define SPISG_REG_CFG_SPI	        0x04
#define SPISG_REG_CFG_START		    0x08
#define SPISG_REG_CFG_BUS		    0x0C
#ifdef CONFIG_SPIAO
#define SPISG_REG_TX_RD_ADDR		0x10
#define SPISG_REG_TX_WR_ADDR		0x14
#define SPISG_REG_RX_RD_ADDR		0x18
#define SPISG_REG_RX_WR_ADDR		0x1C
#define SPISG_REG_TX_FIFO		0x20
#define SPISG_REG_RX_FIFO		0x24
#define SPISG_REG_SHAKE			0x38
#else
#define SPISG_REG_PIO_TX_DATA_L		0x10
#define SPISG_REG_PIO_TX_DATA_H		0x14
#define SPISG_REG_PIO_RX_DATA_L		0x18
#define SPISG_REG_PIO_RX_DATA_H		0x1C
#define SPISG_REG_MEM_TX_ADDR_L		0x10
#define SPISG_REG_MEM_TX_ADDR_H		0x14
#define SPISG_REG_MEM_RX_ADDR_L		0x18
#define SPISG_REG_MEM_RX_ADDR_H		0x1C
#define SPISG_REG_DESC_LIST_L		0x20
#define SPISG_REG_DESC_LIST_H		0x24
#define SPISG_REG_DESC_CURRENT_L	0x28
#define SPISG_REG_DESC_CURRENT_H	0x2c
#endif
#define SPISG_REG_IRQ_STS		    0x30
#define SPISG_REG_IRQ_ENABLE		0x34

/* Bit fields in CFG_READY */
#define	SPI_READY			BIT(0)
#ifdef CONFIG_SPIAO
#define	TEE_OPEN			BIT(1)
#define	B_JOIN_RX			BIT(2)
#define	B_JOIN_TX			BIT(3)
#define	B_THRESH_RX			BIT(4)
#define	B_THRESH_TX			BIT(5)
#define	B_DMA				BIT(6)
#endif

/* Bit fields in CFG_SPI */
#define	SPI_SLAVE_SELECT	GENMASK(3, 2)
#define	SPI_SLAVE_MODE		BIT(1)
#define	SPI_BUS64_MODE		BIT(0)

/* Bit fields in CFG_START */
#define	START_PENDING		BIT(31)
#define	START_EOC			BIT(30)
#define	START_TX_MODE		GENMASK(29, 28)
#define	START_RX_MODE		GENMASK(27, 26)
#define	START_OPERA_MODE	GENMASK(25, 24)
#define	START_DC			BIT(23)
#define	START_BLOCK_SIZE	GENMASK(22, 20)
#define	START_BLOCK_LEN		GENMASK(19, 0)

/* Bit fields in CFG_BUS */
#define	BUS_CPOL			BIT(31)
#define	BUS_CPHA			BIT(30)
#define	BUS_KEEP_SS			BIT(29)
#ifdef CONFIG_SPIAO
#define	BUS_RT				GENMASK(28, 26)
#define	BUS_DUMMY			BIT(25)
#define	BUS_NULL			BIT(24)
#define	BUS_DC_MODE			BIT(23)
#define	BUS_HALF_DUPLEX		BIT(22)
#define	BUS_LANE			GENMASK(21, 20)
#define	BUS_TX_ADJ			GENMASK(19, 16)
#define	BUS_RX_ADJ			GENMASK(15, 12)
#define	BUS_SCLK_DIV		GENMASK(11, 0)
#else
#define	BUS_RT				GENMASK(28, 27)
#define	BUS_DUMMY			BIT(26)
#define	BUS_NULL			BIT(25)
#define	BUS_DC_MODE			BIT(24)
#define	BUS_ENDIAN			BIT(23)
#define	BUS_HALF_DUPLEX		BIT(22)
#define	BUS_LANE			GENMASK(21, 20)
#define	BUS_SS_TO_CLK_GAP	GENMASK(19, 16)
#define	BUS_TX_ADJ			GENMASK(15, 12)
#define	BUS_RX_ADJ			GENMASK(11, 8)
#define	BUS_SCLK_DIV		GENMASK(7, 0)
#endif

#ifdef CONFIG_SPIAO
#define SPISG_FIFO_SIZE		128
/* Bit fields in TX_FIFO */
#define	TX_FIFO_DATA		GENMASK(7, 0)
#define	TX_FIFO_FULL		BIT(8)
#define	TX_FIFO_EMPTY		BIT(9)
#define	TX_FIFO_APB_ERR		BIT(10)
#define	TX_FIFO_COUNT		GENMASK(19, 11)

/* Bit fields in RX_FIFO */
#define	RX_FIFO_DATA		GENMASK(7, 0)
#define	RX_FIFO_FULL		BIT(8)
#define	RX_FIFO_EMPTY		BIT(9)
#define	RX_FIFO_APB_ERR		BIT(10)
#define	RX_FIFO_COUNT		GENMASK(19, 11)
#endif

/* Bit fields in DESC_LIST_H */
#define	DESC_CHAIN_PENDING	BIT(31)

/* Bit fields in IRQ_STS */
#ifdef CONFIG_SPIAO
#define	IRQ_STS_READY			BIT(0)
#define	IRQ_STS_APB_RX_EMPTY		BIT(1)
#define	IRQ_STS_APB_RX_FULL		BIT(2)
#define	IRQ_STS_APB_TX_EMPTY		BIT(3)
#define	IRQ_STS_APB_TX_FULL		BIT(4)
#define	IRQ_STS_RX_FIFO_IRQ		BIT(5)
#define	IRQ_STS_TX_FIFO_IRQ		BIT(6)
#define	IRQ_STS_PHY_DONE		BIT(7)
#define	IRQ_STS_TASK_DONE		BIT(8)
#define	IRQ_STS_ALL_DONE		BIT(9)
#define	IRQ_STS_SPI_CMD_DONE		IRQ_STS_PHY_DONE
#else
#define	IRQ_STS_SPI_CMD_DONE		BIT(10)
#define	IRQ_STS_DESC_CHAIN_DONE		BIT(11)
#endif

typedef struct {
	int16_t	usIoNum;
	int8_t	ucFuncNum;
} xPinCfg_t;

typedef struct {
	xPinCfg_t iocfg[SPI_MAX_CS_NUM];
} xSpiChipSelectConfig_t;

/**
 * @description: This is a configuration structure for a SPI bus.
 *
 * You can use this structure to specify the GPIO pins of the bus.
 */
typedef struct {
	xPinCfg_t iocfg[SPISG_PINS_NUM];
} xSpiBusIoConfig_t;

typedef union {
	uint32_t            uICfg;
	struct  {
		uint32_t		uIBus64En:1;
		uint32_t		uISlaveEn:1;
		uint32_t		uISs:2;
		uint32_t		uIFlashWpPinEn:1;
		uint32_t		uIFlashHoldPinEn:1;
		uint32_t		uIHwPos:1; /* start on vsync rising */
		uint32_t		uIHwNeg:1; /* start on vsync falling */
#ifdef CONFIG_SPIAO
		uint32_t		uIWordGap:6; /* sclks */
		uint32_t		uIMosiIdleLevel:2; /* 0:low, 1:high, 2/3:hold */
		uint32_t		uICsHold:8; /* sclks */
		uint32_t		uICsSetup:8; /* sclks */
#else
		uint32_t		uIRsv:24;
#endif
	} xCfg_b;
} xSpiCfg_t;

typedef union {
	uint32_t			uICfg;
	struct  {
#ifdef CONFIG_SPIAO
		uint32_t		uIBlockNum:23;
#define SPISG_BLOCK_MAX				0x800000
#else
		uint32_t		uIBlockNum:20;
#define SPISG_BLOCK_MAX				0x100000
		uint32_t		uIBlockSize:3;
#endif
		uint32_t		uIDorC:1;
#define	START_DC_DATA	0
#define	START_DC_CMD	1
		uint32_t		uIOpMode:2;
#define	START_OPERA_MODE_WR_CMD		0
#define	START_OPERA_MODE_RD_STS		1
#define	START_OPERA_MODE_WR			2
#define	START_OPERA_MODE_RD			3
		uint32_t		uIRxDataMode:2;
		uint32_t		uITxDataMode:2;
#define	START_TXRX_MODE_NONE		0
#define	START_TXRX_MODE_PIO			1
#define	START_TXRX_MODE_MEM			2
#define	START_TXRX_MODE_SG			3
		uint32_t		uIEoc:1;
		uint32_t		uIPending:1;
	} xCfg_b;
} xSpiCfgStart_t;

typedef union {
	uint32_t			uICfg;
	struct  {
#ifdef CONFIG_SPIAO
		uint32_t		uIClkDiv:12;
#else
		uint32_t		uIClkDiv:8;
#define BUS_CLK_DIV_SHIFT			0
#define BUS_CLK_DIV_WIDTH			8
#define BUS_CLK_DIV_MASK			GENMASK(7, 0)
#define BUS_CLK_DIV_MAX				256
#define BUS_CLK_DIV_MIN				4
#endif
		/* signed, -8~-1 early, 1~7 later */
		uint32_t		uIRxTuning:4;
		uint32_t		uITxTuning:4;
#ifndef CONFIG_SPIAO
		uint32_t		uISsLeadingGap:4;
#endif
		uint32_t		uILane:2;
#define BUS_SINGLE_SPI				0
#define BUS_DUAL_SPI				1
#define BUS_QUAD_SPI				2
		uint32_t		uIHalfDuplexEn:1;
#ifndef CONFIG_SPIAO
		uint32_t		uILittleEndianEn:1;
#endif
		uint32_t		uIDcMode:1;
#define	BUS_DC_PIN_MODE				0
#define	BUS_DC_9BIT_MODE			1
		uint32_t		uINullCtl:1;
		uint32_t		uIDummyCtl:1;
#ifdef CONFIG_SPIAO
		uint32_t		uIReadTurnAround:3;
#else
		uint32_t		uIReadTurnAround:2;
#endif
#define BUS_READ_TURN_AROUND_MAX	3
		uint32_t		uIKeepSs:1;
		uint32_t		uICpha:1;
		uint32_t		uICpol:1;
	} xCfg_b;
} xSpiCfgBus_t;

typedef struct {
	uint32_t			uIValid:1;
	uint32_t			uIEoc:1;
	uint32_t			uIIrq:1;
	uint32_t			uIAct:3;
	uint32_t			uIRing:1;
	uint32_t			uIRsv:1;
	uint32_t			uILen:24;
#define SPISG_SG_LEN_MAX		0x1000000
#define SPISG_SG_TX_LEN_MAX		SPISG_SG_LEN_MAX
#define SPISG_SG_RX_LEN_MAX		SPISG_SG_LEN_MAX
	uint32_t			uIAddr;
} xSpiSgLink_t;

typedef struct {
	xSpiCfgStart_t		xCfgStart;
	xSpiCfgBus_t		xCfgBus;
	uint32_t			uITxPaddrL;
	uint32_t			uITxPaddrH;
	uint32_t			uIRxPaddrL;
	uint32_t			uIRxPaddrH;
#define SPISG_ADDR_MASK		0xFFFFFFFF
#define SPISG_ADDR_SHIFT	32
} xSpiDescriptor_t;

typedef struct {
	xSpiCfg_t					xCfgSpi;
	xSpiCfgStart_t				xCfgStart;
	xSpiCfgBus_t				xCfgBus;
	xSpiController_t			*pxController;
	uint32_t					uIRegBase;
	uint32_t				    uIactualSpeedHz;
	uint8_t				        ucConfigSsLeadingGap;
	uint8_t				        ucConfigSsTrailingGap;
	uint32_t				uIFifoSize;
} xSpisgPri_t;

#ifdef SPISG_MBOX_ENABLE
struct SpiInfo {
	uint32_t uITxAddrL;
	uint32_t uITxAddrH;
	uint32_t uIRxAddrL;
	uint32_t uIRxAddrH;
	uint32_t uIDataLen;
	uint8_t ucCmdLen;
};
#endif // SPISG_MBOX_ENABLE

static inline BaseType_t IsValidSpeed(uint32_t uIMaxSpeedHz)
{
	return (uIMaxSpeedHz >= SPISG_MIN_SPEED_HZ && uIMaxSpeedHz <= SPISG_MAX_SPEED_HZ);
}

#ifdef __cplusplus
}
#endif
#endif				/* __SPISG_H */
