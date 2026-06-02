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
		.ulSetAddr  = MAILBOX_SET_MBOX02,
		.ulClrAddr  = MAILBOX_CLR_MBOX02,
		.ulStatAddr = MAILBOX_STS_MBOX02,
		.ulWrAddr   = MAILBOX_BUF_MBOX02,
		.ulRdAddr   = MAILBOX_BUF_MBOX02,
	},
#endif
	{
		.ucMboxChId = REE2AO_CHANNEL,
		.ulSetAddr  = MAILBOX_SET_MBOX03,
		.ulClrAddr  = MAILBOX_CLR_MBOX03,
		.ulStatAddr = MAILBOX_STS_MBOX03,
		.ulWrAddr   = MAILBOX_BUF_MBOX03,
		.ulRdAddr   = MAILBOX_BUF_MBOX03,
	},
	{
		.ucMboxChId = TEE2AO_CHANNEL,
		.ulSetAddr  = MAILBOX_SET_MBOX05,
		.ulClrAddr  = MAILBOX_CLR_MBOX05,
		.ulStatAddr = MAILBOX_STS_MBOX05,
		.ulWrAddr   = MAILBOX_BUF_MBOX05,
		.ulRdAddr   = MAILBOX_BUF_MBOX05,
	},
	{
		.ucMboxChId = DSPA2AO_CHANNEL,
		.ulSetAddr  = MAILBOX_SET_MBOX12,
		.ulClrAddr  = MAILBOX_CLR_MBOX12,
		.ulStatAddr = MAILBOX_STS_MBOX12,
		.ulWrAddr   = MAILBOX_BUF_MBOX12,
		.ulRdAddr   = MAILBOX_BUF_MBOX12,
	},
	{
		.ucMboxChId = AO2DSPA_CHANNEL,
		.ulSetAddr  = MAILBOX_SET_MBOX13,
		.ulClrAddr  = MAILBOX_CLR_MBOX13,
		.ulStatAddr = MAILBOX_STS_MBOX13,
		.ulWrAddr   = MAILBOX_BUF_MBOX13,
		.ulRdAddr   = MAILBOX_BUF_MBOX13,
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
	{DSPA2AO0, DSPA2AO_CHANNEL},
	{AO2DSPA0, AO2DSPA_CHANNEL},
	{},
};

struct xMboxChan *pxMboxChans = xMboxChans;
struct xMboxIdTab *pxMboxIdTabs = xMboxIdTabs;
