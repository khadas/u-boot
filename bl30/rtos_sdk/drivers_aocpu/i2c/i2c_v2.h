/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef _I2C_V2_H_
#define _I2C_V2_H_
#include "common.h"
#include "semphr.h"
#include <stdbool.h>


#define BIT(nr)				(1UL << (nr))
#define GENMASK_I2C(h, l) \
(((~0UL) << (l)) & (0xffffffffUL >> (32 - 1 - (h))))
// avoid left shit to supply with 1.Do't use (~0UL)
/* CFG RDY fields */
#define DIV_ROUND_UP(n, d) (((n) + (d) - 1) / (d))

#define writel(v, c)  (*(volatile uint32_t *)(c) = v)
#define readl(c)  (*(volatile uint32_t *)(c))

#define RDY_TEE_ONLY		BIT(1)
#define RDY_IF			BIT(0)

/* CFG I2C fields */
#define I2C_RX_THR		GENMASK_I2C(23, 16)
#define I2C_TX_THR		GENMASK_I2C(15, 8)
#define I2C_DMA			BIT(4)
#define I2C_HW_NEG		BIT(3)
#define I2C_HW_POS		BIT(2)
#define I2C_JOIN_RX		BIT(1)
#define I2C_JOIN_TX		BIT(0)

/* CFG BUS fields */
#define BUS_NO_STOP		BIT(18)//after soc c5 support this bit. others invalid.
#define BUS_SPEED_MODE		BIT(17)
#define BUS_SLAVE_MODE		BIT(16)
#define BUS_FILTLE_MASK		GENMASK_I2C(15, 12)
#define BUS_RATIO_MASK		GENMASK_I2C(11, 0)

/* CFG START fields */
#define START_START		BIT(31)
#define START_LEN		GENMASK_I2C(23, 12)
#define START_10_BITS		BIT(11) /*only 7bit now*/
#define START_SLAVE_ADDR	GENMASK_I2C(10, 1)
#define START_READ		BIT(0)
#define START_LEN_MAX	0xfff

/* CFG TX_RX fields */
#define TX_RX_EMPTY		BIT(9)
#define TX_RX_FULL		BIT(8)
#define TX_RX_DATA		GENMASK_I2C(7, 0)

/* SHAKE_BLK_CNT fields */
#define BLK_CNT_MASK		GENMASK_I2C(16, 4)
#define BLK_CNT_SHIFTS		4

/*A9 and new IRQ fields*/
#define A9_NCK_ERROR		BIT(0)
#define A9_RX_EMPTY		BIT(1)
#define A9_RX_FULL		BIT(2)
#define A9_TX_EMPTY		BIT(3)
#define A9_TX_FULL		BIT(4)
#define A9_RX_FIFO_READ		BIT(5)
#define A9_TX_FIFO_WRITE	BIT(6)
#define A9_PHY_DONE		BIT(7)
#define A9_TASK_DONE		BIT(8)
#define A9_ALL_DONE		BIT(9)
#define IRQ_ALL_MASK		0xffff

#define A9_TRANS_DONE		(A9_PHY_DONE | A9_NCK_ERROR)
#define A9_TRANS_ERROR		(A9_NCK_ERROR)

#define I2C_M_RD		0x0001

#define MESON_I2C_CLK_RATE		166666667
#define DEFAULT_I2C_SPEED		100000

#define I2C_MODE_MASTER		0
#define I2C_MODE_SLAVE		1

/**
 * struct i2c_msg - an I2C message
 *
 * @addr:	Slave address
 * @flags:	Flags (see enum dm_i2c_msg_flags)
 * @len:	Length of buffer in bytes, may be 0 for a probe
 * @buf:	Buffer to send/receive, or NULL if no data
 */
struct xI2cMsg {
	uint32_t addr;
	uint32_t flags;
	uint32_t len;
	uint8_t *buf;
};

struct xI2cModule {
	uint32_t I2C_Module_id;
	uint32_t I2C_Mode;
	uint32_t irq_num;
};

struct xMesonI2cPlatdata {
	uint32_t bus_num;
	unsigned long reg;
	uint32_t irq;
	uint8_t slave_addr;
	uint32_t clock_frequency; /* i2c rate */
	uint32_t clkin_rate;
	uint32_t clk_base;
	uint32_t clk_offset;
	uint32_t top_reset_reg;
	uint32_t reset_num;
	uint32_t xfer_done_bits;
	uint32_t xfer_err_bits;
};

struct i2c_regs {
	uint32_t cfg_rdy;
	uint32_t cfg_i2c;
	uint32_t cfg_start;
	uint32_t cfg_bus;
	uint32_t tx_rd_addr;
	uint32_t tx_wr_addr;
	uint32_t rx_rd_addr;
	uint32_t rx_wr_addr;
	uint32_t cfg_tx;
	uint32_t cfg_rx;
	uint32_t reserved1;
	uint32_t reserved2;
	uint32_t cfg_irq_state;
	uint32_t cfg_irq_en;
	uint32_t cfg_shake;
};

struct meson_i2c {
	struct i2c_regs *regs;
	struct xI2cMsg *msg;/* Current I2C message */
	bool last;		/* Whether the message is the last */
	uint32_t count;		/* Number of bytes in the current transfer */
	uint32_t pos;		/* Position of current transfer in message */
	uint32_t fifo_depth;
	struct meson_i2c_data *data;
	uint32_t speed;
	uint32_t clkin_rate;
};

void prvSetBitsLe32(uint32_t *reg, uint32_t set);
void prvClrBitsLe32(uint32_t *reg, uint32_t clr);
void prvClrSetBitsLe32(uint32_t *reg, uint32_t clr, uint32_t set);

int32_t xI2cPortInit(struct xI2cModule *i2c);
int32_t xI2cSetBusSpeed(uint32_t speed, uint32_t module_id);
int32_t xI2cXfer(struct xI2cMsg *msg, uint32_t nmsgs, struct xI2cModule *i2c);
uint32_t xI2cTransferNum(struct xI2cModule *i2c);

void xi2cDumpReg(struct meson_i2c *i2c, const char func[23], int line);
int32_t xI2cMesonWrite(struct xI2cModule *i2c, uint32_t addr, uint8_t offset,
		       uint8_t *buffer, uint32_t len);
int32_t xI2cMesonRead(struct xI2cModule *i2c, uint32_t addr, uint8_t offset,
		      uint8_t *buffer, uint32_t len);
int xI2cMesonWrite16(struct xI2cModule *i2c, unsigned int addr, unsigned int offset,
			unsigned char *buffer, unsigned int len);
int xI2cMesonRead16(struct xI2cModule *i2c, unsigned int addr, unsigned int offset,
		       unsigned char *buffer, unsigned int len);

#endif	/* _I2C_V2_H_ */
