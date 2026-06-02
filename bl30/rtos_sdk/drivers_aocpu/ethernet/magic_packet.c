/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>
#include <suspend.h>
#include "eth.h"
#include "pack_manager.h"
#include "magic_packet.h"

#define DRV_NAME_PREFIX			"MP: "

static uint8_t hwaddr[MAC_ADDR_LEN];

static bool prvMagicPacketHandler(uint8_t *dst, uint8_t *src, uint16_t type,
				  uint8_t *payload, uint16_t length)
{
	uint8_t i;

	(void)dst;
	(void)type;
	(void)length;

	/* Skip the IP section */
	payload += 28;

	/* Prefix check */
	for (i = 0; i < 6; i++) {
		if (*payload != 0xff)
			return false;
		payload++;
	}

	/* Address check */
	for (i = 0; i < 16; i++) {
		if (memcmp(payload, hwaddr, MAC_ADDR_LEN))
			return false;
		payload += MAC_ADDR_LEN;
	}

	printf(DRV_NAME_PREFIX "FROM ");
	for (i = 0; i < MAC_ADDR_LEN; i++)
		printf("%02X%c", src[i], i < (MAC_ADDR_LEN - 1) ? ':' : '\n');

	vETHWakeup(ETH_WAKEUP_MAGIC, false);

	return true;
}

void vMagicPacketInit(void)
{
	vMacGetHwAddr(hwaddr);
	vPackManagerTypeRegister(TYPE_IPv4, prvMagicPacketHandler);
}

void vMagicPacketDeinit(void)
{
	vPackManagerTypeUnregister(TYPE_IPv4, prvMagicPacketHandler);
}
