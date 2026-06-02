/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <interrupt.h>
#include <irq.h>
#include <common.h>
#include <n200_func.h>
#include "mac.h"
#include "phy.h"

#define DRV_NAME_PREFIX		"EPHY-I: "

/* Vendor-specific: Interrupt Source Register */
#define OMNIPHY_ISR		0x1d
#define OMNIPHY_ISR_ANC		BIT(6)	/* Auto-Negotiation complete */
#define OMNIPHY_ISR_LSN		BIT(4)	/* Link Down (link status negated) */

/* Vendor-specific: Interrupt Mask Register */
#define OMNIPHY_IMR		0x1e

static uint16_t phyRegBackup[1];

static void prvPhyIrqHandler(void)
{
	int ret;
	uint32_t tmp = 0;

	ret = xMdioRead(ETH_PHY_ADDR, OMNIPHY_ISR);
	if (ret < 0) {
		printf(DRV_NAME_PREFIX "MDIO READ FAIL\n");
		return;
	}

	if (ret & OMNIPHY_ISR_LSN)
		printf(DRV_NAME_PREFIX "LINK DOWN\n");

	if (ret & OMNIPHY_ISR_ANC)
		printf(DRV_NAME_PREFIX "LINK UP\n");

	/*
	 * NOTE: This needs to be read once to ensure that the next
	 * interruption can be entered normally.
	 */
	ret = xMdioRead(ETH_PHY_ADDR, EPHY_BMSR);
	if (ret < 0)
		printf(DRV_NAME_PREFIX "MDIO READ BMSR FAIL\n");
}

void vPhyInit(void)
{
	int ret;
	uint32_t phyId = 0;

	xPhyReadId(&phyId);
	printf(DRV_NAME_PREFIX "ID: %08x\n", phyId);

	/* Phy register backup */
	ret = xMdioRead(ETH_PHY_ADDR, OMNIPHY_IMR);
	if (ret < 0)
		printf(DRV_NAME_PREFIX "MDIO READ IMR FAIL\n");
	else
		phyRegBackup[0] = (uint16_t)ret;

	xMdioWrite(ETH_PHY_ADDR, OMNIPHY_IMR, 0x007e);
	RegisterIrq(IRQ_ETH_PHY, 2, prvPhyIrqHandler);
	EnableIrq(IRQ_ETH_PHY);
	eclic_set_level_trig(GetIrqInner(IRQ_ETH_PHY));
}

void vPhyDeinit(void)
{
	DisableIrq(IRQ_ETH_PHY);
	UnRegisterIrq(IRQ_ETH_PHY);

	/* Phy register restore */
	xMdioWrite(ETH_PHY_ADDR, OMNIPHY_IMR, phyRegBackup[0]);
}
