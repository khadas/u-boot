/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * platform related header file
 */
#ifndef _MESON_I2C_PLAT_H_
#define _MESON_I2C_PLAT_H_

#ifdef __cplusplus
extern "C" {
#endif
#include "FreeRTOS.h"
#include <common.h>
#include <meson_i2c.h>

#define CLKCTRL_CLK81_GATE_EN             ((0x008e  << 2) + 0xfe000000)

struct xMesonI2cPlatdata i2c_plat_data[] = {
	{ 0, 0xfe066000, 3, 15, 100000, MESON_I2C_CLK_RATE,
						CLKCTRL_CLK81_GATE_EN, 2 }, /* i2c A */
	{ 1, 0xfe066400, 3, 15, 100000, MESON_I2C_CLK_RATE,
						CLKCTRL_CLK81_GATE_EN, 2 }, /* i2c B */
	{ 2, 0xfe066800, 3, 15, 100000, MESON_I2C_CLK_RATE,
						CLKCTRL_CLK81_GATE_EN, 2 }, /* i2c C */
};

#ifdef __cplusplus
}
#endif
#endif /* _MESON_I2C_PLAT_H_ */
