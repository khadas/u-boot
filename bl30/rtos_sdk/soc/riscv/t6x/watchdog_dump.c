/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <common.h>
#include <register.h>
#include "watchdog_dump.h"

#define MMC0_Rd(addr) (*(volatile uint32_t *)(uintptr_t)(((addr) << 2) + 0xfe340000))
#define MMC1_Rd(addr) (*(volatile uint32_t *)(uintptr_t)(((addr) << 2) + 0xfe300000))

#define DMC_CHAN_STS		0x00cf

static const uint32_t dmc_axi_chan_offset[12] = {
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
	0x00b3,
	0x00b3,
};

void vARMAliveCheckDump(void)
{
	int i;

	printf("MONITOR_STS %8x\n", REG32(MONITOR_STATUS));
	printf("IRQ_CTRL %8x\n", REG32(IOTM_IRQ_CTRL));
	printf("CTRL_MODE %8x\n", REG32(IOTM_CTRL_MODE));
	printf("VAPB4_ADDR %8x\n", REG32(VAPB4_MONITOR_ADDR));
	printf("VAPB4_DATA %8x\n", REG32(VAPB4_MONITOR_DATA));
	printf("CAPU_ADDR %8x\n", REG32(CAPU_MONITOR_ADDR));
	printf("CAPU_DATA %8x\n", REG32(CAPU_MONITOR_DATA));

	printf("DMC0_CH_STS %8x\n", MMC0_Rd(DMC_CHAN_STS));

	for (i = 0; i < 12; i++)
		printf("DMC0 AXI%d %8x\n", i, MMC0_Rd(dmc_axi_chan_offset[i]));

	printf("DMC1_CH_STS %8x\n", MMC1_Rd(DMC_CHAN_STS));

	for (i = 0; i < 12; i++)
		printf("DMC1 AXI%d %8x\n", i, MMC1_Rd(dmc_axi_chan_offset[i]));
}
