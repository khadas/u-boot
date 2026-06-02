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
#include <i2c_v2.h>

#define MESON_C5_I2C_CLK_RATE 167000000
#define AO_CLKCTRL_RTC_SYS_CLK0                    ((0x0001  << 2) + 0xffa00000)
#define AO_RESETCTRL_RESET0                        ((0x0000  << 2) + 0xffa02000)
#define MAX_I2C_NUM 4

struct xMesonI2cPlatdata i2c_plat_data[] = {
	{0, 0xffa0e000, 24, 0, 100000, MESON_C5_I2C_CLK_RATE,
		AO_CLKCTRL_RTC_SYS_CLK0, 15, AO_RESETCTRL_RESET0, 15,
		A9_TRANS_DONE, A9_TRANS_ERROR },	/* i2c A */
	{1, 0xffa0e100, 25, 0, 100000, MESON_C5_I2C_CLK_RATE,
		AO_CLKCTRL_RTC_SYS_CLK0, 16, AO_RESETCTRL_RESET0, 16,
		A9_TRANS_DONE, A9_TRANS_ERROR },	/* i2c B */
	{2, 0xffa0e200, 26, 0, 100000, MESON_C5_I2C_CLK_RATE,
		AO_CLKCTRL_RTC_SYS_CLK0, 17, AO_RESETCTRL_RESET0, 17,
		A9_TRANS_DONE, A9_TRANS_ERROR },	/* i2c C */
	{3, 0xffa0e300, 27, 0, 100000, MESON_C5_I2C_CLK_RATE,
		AO_CLKCTRL_RTC_SYS_CLK0, 18, AO_RESETCTRL_RESET0, 18,
		A9_TRANS_DONE, A9_TRANS_ERROR },	/* i2c D */
};

struct meson_i2c i2cs[MAX_I2C_NUM];

#ifdef __cplusplus
}
#endif
#endif /* _MESON_I2C_PLAT_H_ */
