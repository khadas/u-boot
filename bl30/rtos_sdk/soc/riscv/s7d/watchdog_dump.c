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

#define DMC_CHAN_STS		0x00cf

static const uint16_t dmc_axi_chan_offset[15] = {
	0x0084,
	0x0088,
	0x008d,
	0x0093,
	0x0098,
	0x009c,
	0x00a3,
	0x00a8,
	0x00ad,
	0x00b3,
	0x00b8,
	0x00bd,
	0x00c3,
	0x00c8,
	0x00cd,
};

void vARMAliveCheckDump(void)
{
	int i;

	printf("DMC0_CH_STS %8x\n", MMC0_Rd(DMC_CHAN_STS));

	for (i = 0; i < 15; i++)
		printf("DMC0 AXI%d %8x\n", i, MMC0_Rd(dmc_axi_chan_offset[i]));
}
