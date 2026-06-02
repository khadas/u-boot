/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __NET_IPV4_H_
#define __NET_IPV4_H_

#include <common.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* @binding DATA_TYPE_IPV4_ADDR */
extern u8 ipv4Address[];
extern u8 ipv4Mask[];

void vIPv4Init(void);
void vIPv4Deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* __NET_IPV4_H_ */
