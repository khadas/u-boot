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

void vSpisg0BoardInit(void);

#ifdef CONFIG_SPI_TEST
#define SPI_TEST_RETRY	2
void vSpiMasterTestTask(void *param);
#endif

#ifdef __cplusplus
}
#endif
#endif /* _MESON_SPI_TEST_H_ */
