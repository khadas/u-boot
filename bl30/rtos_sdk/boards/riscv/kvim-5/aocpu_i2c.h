/*
 * Copyright (c) 2026 Khadas Technology Co.,Ltd. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef _AOCPU_I2C_H_
#define _AOCPU_I2C_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define AOCPU_I2C_BUS 0

int32_t xAocpuI2cInit(void);
int32_t xAocpuI2cRead(uint8_t addr, uint8_t reg, uint8_t *buf, uint32_t len);
int32_t xAocpuI2cWrite(uint8_t addr, uint8_t reg, uint8_t *buf, uint32_t len);
int32_t xAocpuI2cXfer(uint8_t addr, uint8_t *tx_buf, uint32_t tx_len,
		      uint8_t *rx_buf, uint32_t rx_len);

#ifdef __cplusplus
}
#endif
#endif /* _AOCPU_I2C_H_ */
