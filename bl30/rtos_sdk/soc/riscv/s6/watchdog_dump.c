/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <common.h>
#include <register.h>
#include "watchdog_dump.h"

#define MMC0_Rd(addr) (*(volatile uint32_t *)(uintptr_t)(((addr) << 2) + 0xfe036000))

#define DMC_CHAN_STS		0x00d8

void vARMAliveCheckDump(void)
{
	int i;

	printf("DMC0_CH_STS %8x\n", MMC0_Rd(DMC_CHAN_STS));

	for (i = 0; i < 24; i++)
		printf("DMC0 AXI%d %8x\n", i, MMC0_Rd(0xc0 + i));
}
