/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef _MESON_SPI_TEST_H_
#define _MESON_SPI_TEST_H_

#ifdef __cplusplus
extern "C" {
#endif

void vSpicc1Init(void);
#if CONFIG_SPI_TEST
void vSpicc1Test(void);
#endif

#ifdef __cplusplus
}
#endif
#endif /* _MESON_SPI_TEST_H_ */
