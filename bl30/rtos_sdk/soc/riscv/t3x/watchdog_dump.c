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
#define MMC1_Rd(addr) (*(volatile uint32_t *)(uintptr_t)(((addr) << 2) + 0xfe032000))

#define DMC_CHAN_STS		0x00bc

static unsigned int mmc_read(int num, unsigned int addr)
{
	unsigned int val = 0;

	switch (num) {
	case 0:
		val = MMC0_Rd(addr);
		break;
	case 1:
		val = MMC1_Rd(addr);
		break;
	}

	return val;
}

void vARMAliveCheckDump(void)
{
	int i, j;

	for (i = 0; i < 2; i++) {
		printf("DMC%d_CH_STS %8x\n", i, mmc_read(i, DMC_CHAN_STS));

		for (j = 0; j < 9; j++)
			printf("DMC%d AXI%d %8x\n", i, j, mmc_read(i, 0xa0 + j));
	}
}
