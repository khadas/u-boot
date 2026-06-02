/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>
#include <common.h>
#include <mailbox-api.h>
#include "eth.h"
#include "eth_mbox.h"
#include "ipv4.h"
#include "mdns_offload.h"

#define PAYLOAD_DATA_SIZE		(MBOX_BUF_LEN - 4)

#pragma pack(push, 1)
struct mbox_payload {
	uint8_t ctrl;
	uint8_t type;
	uint8_t len;
	uint8_t mode;
	uint8_t data[PAYLOAD_DATA_SIZE];
};
#pragma pack(pop)

#define CTRL_FLAG_WRITE			BIT(1)	/* 0: Read  1: Write */
#define CTRL_FLAG_START			BIT(2)
#define CTRL_FLAG_APPEND		BIT(3)
#define CTRL_FLAG_STOP			BIT(4)

struct eth_mbox_buff {
	uint8_t type;
	void *data;
	void (*cb)(bool pre_call, void **pp_data);
};

#define ETH_MBOX_BUFFER_CB(TYPE, DATA, CALLBACK) \
	{ \
		.type		= TYPE, \
		.data		= DATA, \
		.cb		= CALLBACK, \
	} \

#define ETH_MBOX_BUFFER(TYPE, DATA) \
	ETH_MBOX_BUFFER_CB(TYPE, DATA, NULL)

/* Binding Type Definition */
#define DATA_TYPE_RESERVED		0x00	/* Reserved */
#define DATA_TYPE_WKUP_REASON		0x01	/* Get wakeup reason */
#define DATA_TYPE_WKUP_SRC		0x02	/* Controlling the sources that can wake up */
#define DATA_TYPE_IPV4_ADDR		0x03	/* Set IPv4 address */
#define DATA_TYPE_OFFLOADSTATE		0x04	/* For mDNS offload */
#define DATA_TYPE_RESET_ALL		0x05	/* For mDNS offload */
#define DATA_TYPE_RECORD_KEY		0x06	/* For mDNS offload */
#define DATA_TYPE_ADD_RESPONSE		0x07	/* For mDNS offload */
#define DATA_TYPE_REMOVE_RESPONSE	0x08	/* For mDNS offload */
#define DATA_TYPE_RESET_HITCOUNT	0x09	/* For mDNS offload */
#define DATA_TYPE_RESET_MISSCOUNT	0x0a	/* For mDNS offload */
#define DATA_TYPE_ADD_PASST		0x0b	/* For mDNS offload */
#define DATA_TYPE_REMOVE_PASST		0x0c	/* For mDNS offload */
#define DATA_TYPE_PASST_BEHAVIOR	0x0d	/* For mDNS offload */
#define DATA_TYPE_MDNS_FRAME_SIZE	0x0e	/* For mDNS offload */
#define DATA_TYPE_MDNS_FRAME_INFO	0x0f	/* For mDNS offload */
#define DATA_TYPE_GET_PASST_STATUS	0x10	/* For mDNS offload */
#define DATA_TYPE_IPV4_MASK		0x11	/* Set IPv4 Mask */
#define DATA_TYPE_SET_WAKEUP_PORT_NUM	0x12	/* For wakeup port */
#define DATA_TYPE_SET_WAKEUP_PORT	0x13	/* For wakeup port */

/* Binding commands and buffers */
static struct eth_mbox_buff list[] = {
	ETH_MBOX_BUFFER(DATA_TYPE_RESERVED, NULL),
	ETH_MBOX_BUFFER(DATA_TYPE_WKUP_REASON, &ethWakeupReason),
	ETH_MBOX_BUFFER(DATA_TYPE_WKUP_SRC, &ethWakeupSrc),
#if defined(CONFIG_NET_IPV4)
	ETH_MBOX_BUFFER(DATA_TYPE_IPV4_ADDR, &ipv4Address),
	ETH_MBOX_BUFFER(DATA_TYPE_IPV4_MASK, &ipv4Mask),
#endif
#if defined(CONFIG_NET_MDNSOFFLOAD)
	ETH_MBOX_BUFFER_CB(DATA_TYPE_OFFLOADSTATE, NULL, mdns_set_offload_state),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_RESET_ALL, NULL, mdns_reset_all),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_RECORD_KEY, NULL, mdns_set_get_record_key),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_ADD_RESPONSE, NULL, mdns_add_response),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_REMOVE_RESPONSE, NULL, mdns_remove_response),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_RESET_HITCOUNT, NULL, mdns_get_reset_hit_count),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_RESET_MISSCOUNT, NULL, mdns_get_reset_miss_count),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_ADD_PASST, NULL, mdns_add_pass_through),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_REMOVE_PASST, NULL, mdns_remove_pass_through),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_PASST_BEHAVIOR, NULL, mdns_set_pass_through_behavior),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_MDNS_FRAME_SIZE, NULL, mdns_get_frame_size),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_MDNS_FRAME_INFO, NULL, mdns_get_frame_info),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_GET_PASST_STATUS, NULL, mdns_get_pass_through_status),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_SET_WAKEUP_PORT_NUM, NULL, mdns_set_wakeup_port_num),
	ETH_MBOX_BUFFER_CB(DATA_TYPE_SET_WAKEUP_PORT, NULL, mdns_set_wakeup_port),
#endif
};

static uint16_t offset;
static struct eth_mbox_buff *cur = &list[0];

void *xEthMboxHandler(void *msg)
{
	struct mbox_payload *p = (struct mbox_payload *)msg;
	uint8_t i;

	if (cur->type == p->type)
		goto transfer;

	/* Find buffer */
	for (i = 0; i < ARRAY_SIZE(list); i++) {
		if (list[i].type == p->type) {
			cur = &list[i];
			break;
		}
	}
	/* Not find */
	if (cur->type != p->type)
		return NULL;

transfer:
	/* Data transmission starts */
	if (p->ctrl & CTRL_FLAG_START) {
		offset = 0;
		if (cur->cb)
			cur->cb(true, &cur->data);
	}

	/* Copying data */
	if (cur->data && p->len) {
		if (p->ctrl & CTRL_FLAG_WRITE)
			memcpy((uint8_t *)cur->data + offset, p->data, p->len);
		else
			memcpy(p->data, (uint8_t *)cur->data + offset, p->len);
	}

	/* Append data */
	if (p->ctrl & CTRL_FLAG_APPEND)
		offset += p->len;

	/* Data transmission stops */
	if (p->ctrl & CTRL_FLAG_STOP) {
		if (cur->cb)
			cur->cb(false, &cur->data);
		offset = 0;
	}

	return NULL;
}
