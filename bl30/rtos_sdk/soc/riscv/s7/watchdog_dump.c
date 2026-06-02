/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <common.h>
#include "watchdog_dump.h"

#define MMC0_Rd(addr) (*(volatile uint32_t *)(uintptr_t)(((addr) << 2) + 0xfe036000))
#define DMC_CHAN_STS 0x00cc

static const uint16_t dmc_axi_chan_offset[14] = {
	0x00a0,
	0x00a1,
	0x00a2,
	0x00a3,
	0x00a4,
	0x00a5,
	0x00a6,
	0x00a7,
	0x00a8,
	0x00b3,
	0x00b7,
	0x00bb,
	0x00bf,
	0x00c3,
};

void vARMAliveCheckDump(void)
{
	int i;

	printf("DMC0_CH_STS %8x\n", MMC0_Rd(DMC_CHAN_STS));

	for (i = 0; i < 14; i++)
		printf("DMC0 AXI%d %8x\n", i, MMC0_Rd(dmc_axi_chan_offset[i]));
}
