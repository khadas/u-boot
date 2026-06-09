/*
 * Copyright (c) 2026 Khadas Technology Co.,Ltd. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <stdio.h>
#include "FreeRTOS.h"
#include "common.h"
#include "i2c_v2.h"
#include "aocpu_i2c.h"
#include "register.h"

static struct xI2cModule xAocpuI2c = {
	.I2C_Module_id = AOCPU_I2C_BUS,
	.I2C_Mode = I2C_MODE_MASTER,
};

static void vAocpuI2cPinmuxInit(void)
{
	/*
	 * AO I2C0 uses GPIOD_6/7 function 1.
	 * Each AO pinmux field is 4 bits wide.
	 */
	REG32_UPDATE_BITS(PADCTRL_PIN_MUX_REGAO_2, GENMASK(31, 24), 0x11 << 24);
	REG32_SET_BITS(PADCTRL_GPIOD_PULL_EN, BIT(6) | BIT(7));
	REG32_SET_BITS(PADCTRL_GPIOD_PULL_UP, BIT(6) | BIT(7));
}

int32_t xAocpuI2cInit(void)
{
	vAocpuI2cPinmuxInit();

	return xI2cPortInit(&xAocpuI2c);
}

int32_t xAocpuI2cRead(uint8_t addr, uint8_t reg, uint8_t *buf, uint32_t len)
{
	if (!buf || !len)
		return -1;

	return xI2cMesonRead(&xAocpuI2c, addr, reg, buf, len);
}

int32_t xAocpuI2cWrite(uint8_t addr, uint8_t reg, uint8_t *buf, uint32_t len)
{
	if (!buf || !len)
		return -1;

	return xI2cMesonWrite(&xAocpuI2c, addr, reg, buf, len);
}

int32_t xAocpuI2cXfer(uint8_t addr, uint8_t *tx_buf, uint32_t tx_len,
		      uint8_t *rx_buf, uint32_t rx_len)
{
	struct xI2cMsg msg[2];
	uint32_t nmsgs = 0;

	if (tx_buf && tx_len) {
		msg[nmsgs].addr = addr;
		msg[nmsgs].flags = 0;
		msg[nmsgs].len = tx_len;
		msg[nmsgs].buf = tx_buf;
		nmsgs++;
	}

	if (rx_buf && rx_len) {
		msg[nmsgs].addr = addr;
		msg[nmsgs].flags = I2C_M_RD;
		msg[nmsgs].len = rx_len;
		msg[nmsgs].buf = rx_buf;
		nmsgs++;
	}

	if (!nmsgs)
		return -1;

	return xI2cXfer(msg, nmsgs, &xAocpuI2c);
}
