/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "mailbox_soc.h"
#include "mailbox_api.h"

#define MBTAG "AOCPU"
#define PRINT_ERR(...) printf(__VA_ARGS__)
#define PRINT_DBG(...) //printf(__VA_ARGS__)
#define PRINT(...) printf(__VA_ARGS__)

struct xMboxChan xMboxChans[] = {
#if (configENABLE_MAILBOX_SEND != 0)
	{
		.ucMboxChId = AO2REE_CHANNEL,
		.ulSetAddr  = HIU_MAILBOX_SET_2,
		.ulClrAddr  = HIU_MAILBOX_CLR_2,
		.ulStatAddr = HIU_MAILBOX_STAT_2,
		.ulWrAddr   = MAILBOX_AO2REE,
		.ulRdAddr   = MAILBOX_AO2REE,
	},
#endif
	{
		.ucMboxChId = REE2AO_CHANNEL,
		.ulSetAddr  = HIU_MAILBOX_SET_3,
		.ulClrAddr  = HIU_MAILBOX_CLR_3,
		.ulStatAddr = HIU_MAILBOX_STAT_3,
		.ulWrAddr   = MAILBOX_REE2AO,
		.ulRdAddr   = MAILBOX_REE2AO,
	},
	{
		.ucMboxChId = TEE2AO_CHANNEL,
		.ulSetAddr  = HIU_MAILBOX_SET_1,
		.ulClrAddr  = HIU_MAILBOX_CLR_1,
		.ulStatAddr = HIU_MAILBOX_STAT_1,
		.ulWrAddr   = MAILBOX_TEE2AO,
		.ulRdAddr   = MAILBOX_TEE2AO,
	},
	{},
};

struct xMboxIdTab xMboxIdTabs[] = {
	{AO2REE0, AO2REE_CHANNEL},
	{AO2REE1, AO2REE_CHANNEL},
	{AO2REE2, AO2REE_CHANNEL},
	{AO2REE3, AO2REE_CHANNEL},
	{AO2REE4, AO2REE_CHANNEL},
	{AO2REE5, AO2REE_CHANNEL},
	{AO2REE6, AO2REE_CHANNEL},
	{AO2REE7, AO2REE_CHANNEL},
	{AO2REE8, AO2REE_CHANNEL},
	{AO2REE9, AO2REE_CHANNEL},
	{AO2REE10, AO2REE_CHANNEL},
	{REE2AO0, REE2AO_CHANNEL},
	{TEE2AO0, TEE2AO_CHANNEL},
	{},
};

struct xMboxChan *pxMboxChans = xMboxChans;
struct xMboxIdTab *pxMboxIdTabs = xMboxIdTabs;
