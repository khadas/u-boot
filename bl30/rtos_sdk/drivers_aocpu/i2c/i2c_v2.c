/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "common.h"
#include "FreeRTOS.h"
#include <stdint.h>
#include <stdio.h>
#include <task.h>
#include "i2c_v2.h"
#include <i2c_v2_plat.h>
#include <string.h>
#include "portmacro.h"
#include <interrupt.h>
#include "drv_errno.h"
#include "timer_source.h"

#define ERR_I2C(errno) (DRV_ERRNO_I2C_BASE | errno)

#define I2C_TIMEOUT_MS			(1000 * 100)

void prvSetBitsLe32(uint32_t *reg, uint32_t set)
{
	uint32_t val;

	val = REG32(reg);
	val |= (set);
	REG32(reg) = val;
}

void prvClrBitsLe32(uint32_t *reg, uint32_t clr)
{
	uint32_t val;

	val = REG32(reg);
	val &= (~(clr));
	REG32(reg) = val;
}

void prvClrSetBitsLe32(uint32_t *reg, uint32_t clr, uint32_t set)
{
	uint32_t val;

	val = REG32(reg);
	val &= (~(clr));
	val |= (set);
	REG32(reg) = val;
}


static int controller_is_error(struct meson_i2c *i2c)
{
	int ret = 0;

	if (readl(&i2c->regs->cfg_irq_state) & A9_TRANS_ERROR) {
		iprintf("meson i2c: NACK TRANS_ERROR\n");
		ret = ERR_I2C(DRV_ERROR_ACCESS);
	}

	return ret;
}

static int controller_is_done(struct meson_i2c *i2c)
{
	return readl(&i2c->regs->cfg_irq_state) & A9_TRANS_DONE;
}

static void clear_irq_status(struct meson_i2c *i2c, uint32_t irq_bits)
{
	writel(irq_bits, &i2c->regs->cfg_irq_state);
}

static int wait_controller_done(struct meson_i2c *i2c)
{
	unsigned long  time_cnt = 0;
	int ret = 0;

	while (!controller_is_done(i2c)) {
		udelay(1);
		if (time_cnt++ > I2C_TIMEOUT_MS) {
			iprintf("meson i2c: wait phy done timeout\n");
			return ERR_I2C(DRV_ERROR_TIMEOUT);
		}
	}
	ret = controller_is_error(i2c);

	return ret;
}

static uint32_t get_tx_count(struct meson_i2c *i2c)
{
	uint32_t rd_val;

	rd_val = (readl(&i2c->regs->cfg_shake) & BLK_CNT_MASK) >> BLK_CNT_SHIFTS;

	return rd_val;
}

static int wait_tx_done(struct meson_i2c *i2c, uint32_t des_count)
{
	unsigned long  time_cnt = 0;
	int ret = 0;

	while (get_tx_count(i2c) != des_count) {
		udelay(1);
		if (time_cnt++ > I2C_TIMEOUT_MS) {
			iprintf("meson i2c: tx wait timeout\n");
			return ERR_I2C(DRV_ERROR_TIMEOUT);
		}
		ret = controller_is_error(i2c);
		if (ret)
			return ret;
	}

	return ret;
}

/*
 * Retrieve data for the current transfer (which can be at most 8
 * bytes) from the device internal buffer.
 */
static void meson_i2c_push_data_to_user(struct meson_i2c *i2c, uint8_t data)
{
	uint8_t *buf;

	if (!i2c->msg || !i2c->msg->buf)
		return;
	buf = i2c->msg->buf + i2c->pos;
	i2c->count = 1;
	*buf = data;
}

/*
 * Write data for the current transfer (which can be at most 8 bytes)
 * to the device internal buffer.
 */
static void meson_i2c_put_data(struct meson_i2c *i2c, uint8_t *buf, int len)
{
	int i;

	if (!buf || len == 0) {//this i2c module when trans 0 byte, must put at least 1.
		writel(0x00,  &i2c->regs->cfg_tx);
		return;
	}
	for (i = 0; i < len; i++, buf++) {
		writel(*buf, &i2c->regs->cfg_tx);
#if I2C_DEBUG
		iprintf("meson i2c: write data:0x%x sequence%d\n", *buf, i);
#endif
	}
}

/*
 * Prepare the next transfer: pick the next 8 bytes in the remaining
 * part of message and write tokens and data (if needed) to the
 * device.
 */
static void meson_i2c_prepare_xfer(struct meson_i2c *i2c)
{
	bool write;

	if (!i2c->msg)
		return;

	write = !(i2c->msg->flags & I2C_M_RD);
	if (write) {
		i2c->count = MIN(i2c->msg->len - i2c->pos, i2c->fifo_depth);
		meson_i2c_put_data(i2c, i2c->msg->buf + i2c->pos, i2c->count);
	}
}

static int meson_i2c_do_start(struct meson_i2c *i2c, struct xI2cMsg *msg)
{
	unsigned int reg_val, len = msg->len;

	if (len > START_LEN_MAX) {
		iprintf("meson i2c: invalid transfer length %u\n", len);
		return ERR_I2C(DRV_ERROR_PARAMETER);
	}
	reg_val = (msg->addr << 1) +
				((msg->flags & I2C_M_RD) ? START_READ : 0) +
				(len << 12);
	prvClrSetBitsLe32(&i2c->regs->cfg_start, START_SLAVE_ADDR | START_READ | START_LEN,
					reg_val);

	return 0;
}

static void meson_i2c_add_stop(struct meson_i2c *i2c)
{
	prvClrBitsLe32(&i2c->regs->cfg_bus, BUS_NO_STOP);
}

static void meson_i2c_reset_fifo(struct meson_i2c *i2c)
{
	writel(0x00, &i2c->regs->tx_rd_addr);
	writel(0x00, &i2c->regs->tx_wr_addr);
	writel(0x00, &i2c->regs->rx_rd_addr);
	writel(0x00, &i2c->regs->rx_wr_addr);
}

static int meson_i2c_set_speed(struct meson_i2c *i2c)
{
	unsigned long clk_rate = MESON_I2C_CLK_RATE;
	unsigned int div;

	div = clk_rate / i2c->speed;
	/* clock divider has 12 bits */
	if (div >= (1 << 12)) {
		iprintf("meson i2c: requested bus frequency too low\n");
		div = (1 << 12) - 1;
	} else if (div <= 8) {
		//if b_ratio<=8, chip will set SCL = clk/8
		iprintf("meson i2c: requested bus frequency too high\n");
	}
	prvClrSetBitsLe32(&i2c->regs->cfg_bus, BUS_SPEED_MODE, BUS_SPEED_MODE);
	/*CFG_BUS reg:11 - 0 bits*/
	prvClrSetBitsLe32(&i2c->regs->cfg_bus, BUS_RATIO_MASK, div);

	return 0;
}

static void meson_i2c_init(struct meson_i2c *i2c)
{
	prvClrBitsLe32(&i2c->regs->cfg_start, START_START);
	prvClrSetBitsLe32(&i2c->regs->cfg_bus,
			BUS_FILTLE_MASK | BUS_NO_STOP, 1 << 12 | BUS_NO_STOP);
	clear_irq_status(i2c, IRQ_ALL_MASK);
	/*
	 * no need irq in polling mode.
	 */
	writel(0, &i2c->regs->cfg_irq_en);
	//set fifo depth and should clear dma mode avoid tcon set DMA before
	prvClrSetBitsLe32(&i2c->regs->cfg_i2c,
			I2C_DMA | I2C_RX_THR | I2C_TX_THR, 16 << 16 | 16 << 8);
	i2c->fifo_depth = 16;
	meson_i2c_reset_fifo(i2c);
	meson_i2c_set_speed(i2c);
}

static int meson_i2c_xfer_msg(uint32_t i2c_id, struct xI2cMsg *msg,
			      int last)
{
	unsigned long time_count;
	int32_t rd_val;
	int ret;
	struct meson_i2c *i2c;

	taskENTER_CRITICAL();
#if I2C_DEBUG
	iprintf("meson i2c: %s addr 0x%x len %u\n", (msg->flags & I2C_M_RD) ? "read" : "write",
		msg->addr, msg->len);
#endif
	i2c = &i2cs[i2c_id];
	meson_i2c_init(i2c);//must init i2c in every xfer
	i2c->msg = msg;
	i2c->last = last;
	i2c->pos = 0;
	i2c->count = 0;
	if (last)
		meson_i2c_add_stop(i2c);
	//fill trans len, slave addr and R/W cmd for this msg
	ret = meson_i2c_do_start(i2c, msg);
	if (ret)
		goto xfer_out;
	/* start the transfer */
	prvSetBitsLe32(&i2c->regs->cfg_start, START_START);
	do {
		if (msg->flags & I2C_M_RD) {//for rx
			time_count = 0;
			do {
				rd_val = readl(&i2c->regs->cfg_rx);
				if (time_count++ > I2C_TIMEOUT_MS) {
					iprintf("meson i2c: rx timeout\n");
					ret = ERR_I2C(DRV_ERROR_TIMEOUT);
					goto xfer_out;
				}
				ret = controller_is_error(i2c);
				if (ret)
					goto xfer_out;
			} while (rd_val & TX_RX_EMPTY);//waiting data
			meson_i2c_push_data_to_user(i2c, rd_val & TX_RX_DATA);
		} else { //for tx
			meson_i2c_prepare_xfer(i2c);
			ret = wait_tx_done(i2c, i2c->pos + i2c->count);
			if (ret) {
				iprintf("meson i2c: tx wait error\n");
				goto xfer_out;
			}
		}
		i2c->pos += i2c->count;
	} while (i2c->pos < msg->len);

	ret = wait_controller_done(i2c);
	if (ret)
		iprintf("meson i2c: wait phy done error\n");

xfer_out:
	clear_irq_status(i2c, IRQ_ALL_MASK);
	meson_i2c_reset_fifo(i2c);
	taskEXIT_CRITICAL();

	return ret;
}

int32_t xI2cXfer(struct xI2cMsg *msg, uint32_t nmsgs, struct xI2cModule *i2c)
{
	uint32_t i;
	int32_t ret;

	if (!msg || !i2c) {
		iprintf("meson i2c: invalid parameter\n");
		return ERR_I2C(DRV_ERROR_PARAMETER);
	}
	for (i = 0; i < nmsgs; i++) {
		if ((msg + i)->len && !(msg + i)->buf) {
			iprintf("meson i2c: null buffer with len\n");
			return ERR_I2C(DRV_ERROR_PARAMETER);
		}
		ret = meson_i2c_xfer_msg(i2c->I2C_Module_id, msg + i, i == (nmsgs - 1));
		if (ret) {
			iprintf("meson_i2c_xfer  error\n");
			return ret;
		}
	}

	return 0;
}

int32_t xI2cSetBusSpeed(uint32_t speed, uint32_t module_id)
{
	i2cs[module_id].speed = speed;

	return 0;
}

/*
 *i2c master platform data init
 */
int32_t xI2cPortInit(struct xI2cModule *i2cModule)
{
	struct xMesonI2cPlatdata *cur_plat = NULL;
	struct meson_i2c *i2c;

	if (!i2cModule) {
		printf("meson i2c: Null i2cModule");
		return ERR_I2C(DRV_ERROR_PARAMETER);
	}
	if (i2cModule->I2C_Module_id > MAX_I2C_NUM - 1) {
		printf("meson i2c: invalid i2c id");
		return ERR_I2C(DRV_ERROR_PARAMETER);
	}

	cur_plat = &i2c_plat_data[i2cModule->I2C_Module_id];
	i2c = &i2cs[i2cModule->I2C_Module_id];
	i2c->regs = (struct i2c_regs *)cur_plat->reg;
	i2c->speed = DEFAULT_I2C_SPEED;

	return 0;
}

int xI2cMesonRead16(struct xI2cModule *i2c, unsigned int addr, unsigned int offset,
		       unsigned char *buffer, unsigned int len)
{
	struct xI2cMsg msg[2], *ptr;
	char offset_buf[2];
	unsigned int msg_count;
	int ret;

	if (!len) {
		iprintf("invalid length\n");
		return ERR_I2C(DRV_ERROR_PARAMETER);
	}

	offset_buf[0] = offset >> 8;
	offset_buf[1] = offset & 0xff;
	ptr = msg;

	ptr->addr = addr;
	ptr->flags = 0;
	ptr->len = 2;
	ptr->buf = (uint8_t *)offset_buf;
	ptr++;

	ptr->addr = addr;
	ptr->flags = I2C_M_RD;
	ptr->len = len;
	ptr->buf = buffer;
	ptr++;

	msg_count = ptr - msg;
	ret = xI2cXfer(msg, msg_count, i2c);
	if (ret < 0) {
		iprintf("meson i2c: read failed\n");
		return ret;
	}

	return 0;
}

int xI2cMesonWrite16(struct xI2cModule *i2c, unsigned int addr, unsigned int offset,
			unsigned char *buffer, unsigned int len)
{
	struct xI2cMsg msg[1];
	int ret = 0;
	unsigned char buf[len + 2];

	buf[0] = offset >> 8;
	buf[1] = offset & 0xff;
	msg->addr = addr;
	msg->len = len + 2;/* addr's length + len */
	msg->buf = buf;
	msg->flags = 0;

	memcpy(&buf[2], buffer, len);
	ret = xI2cXfer(msg, 1, i2c);
	if (ret < 0) {
		iprintf("meson i2c: write failed\n");
		return ret;
	}

	return 0;
}

int32_t xI2cMesonRead(struct xI2cModule *i2c, uint32_t addr, uint8_t offset,
		      uint8_t *buffer, uint32_t len)
{
	struct xI2cMsg msg[2], *ptr;
	uint32_t msg_count;
	int32_t ret;

	if (!len) {
		iprintf("invalid length\n");
		return ERR_I2C(DRV_ERROR_PARAMETER);
	}

	ptr = msg;

	ptr->addr = addr;
	ptr->flags = 0;
	ptr->len = 1;
	ptr->buf = &offset;
	ptr++;

	ptr->addr = addr;
	ptr->flags = I2C_M_RD;
	ptr->len = len;
	ptr->buf = buffer;
	ptr++;

	msg_count = ptr - msg;
	ret = xI2cXfer(msg, msg_count, i2c);
	if (ret < 0) {
		iprintf("i2c transfer read failed\n");
		return ret;
	}

	return 0;
}

int32_t xI2cMesonWrite(struct xI2cModule *i2c, uint32_t addr, uint8_t offset,
		       uint8_t *buffer, uint32_t len)
{
	struct xI2cMsg msg[1];
	int32_t ret = 0;
	uint8_t buf[len + 1];

	buf[0] = offset;

	msg->addr = addr;
	msg->len = len + 1;	/* addr's length + len */
	msg->buf = buf;
	msg->flags = 0;

	memcpy(&buf[1], buffer, len);
	ret = xI2cXfer(msg, 1, i2c);
	if (ret < 0) {
		iprintf("i2c transfer write failed\n");
		return ret;
	}

	return 0;
}

