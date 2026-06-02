/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <common.h>
#include <stdint.h>
#include <ipv4.h>

#define DRV_NAME_PREFIX			"IPv4: "

u8 ipv4Address[4];
u8 ipv4Mask[4];

void vIPv4Init(void)
{
	printf(DRV_NAME_PREFIX "ADDR: %d.%d.%d.%d\n", ipv4Address[0],
	       ipv4Address[1], ipv4Address[2], ipv4Address[3]);
	printf(DRV_NAME_PREFIX "Mask: %d.%d.%d.%d\n", ipv4Mask[0],
	       ipv4Mask[1], ipv4Mask[2], ipv4Mask[3]);
}

void vIPv4Deinit(void)
{
}
