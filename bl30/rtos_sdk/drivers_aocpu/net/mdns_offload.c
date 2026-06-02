/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <string.h>
#include <FreeRTOS.h>
#include <eth-data.h>
#include "eth.h"
#include "pack_manager.h"
#include "ipv4.h"
#include "mdns_offload.h"

#if defined(STATISTICAL_TIME_PROCESS_FRAME) || \
	defined(STATISTICAL_TIME_WAKEUP) || \
	defined(STATISTICAL_TIME_RX_FRAME)
#include "timer_source.h"
#endif

#ifdef STATISTICAL_TIME_PROCESS_FRAME
static u32 t1, t2, t3, t4, t5, t6;
#endif

#ifdef STATISTICAL_TIME_RX_FRAME
static u32 ts, td, nsec, msec;
#endif

#ifdef STATISTICAL_TIME_WAKEUP
static u32 wake_up_t1, wake_up_t2;
#endif

#ifdef MDNS_IPV6
static u8 ipv6_ip_src_addr[IPV6_ADDR_LEN];
#endif

// ipv4 multi mac dst addr 01:00:5e:00:00:fb
static u8 multi_ipv4_mac_dst_addr[MAC_ADDR_LEN] = {0x01, 0x00, 0x5e, 0x00, 0x00, 0xfb};
// ipv4 multi ip dst addr  224.0.0.251
static u8 multi_ipv4_ip_dst_addr[IPV4_ADDR_LEN] = {0xe0, 0x00, 0x00, 0xfb};
struct mdns_offload_tag mdns_offload;
static struct mdns_offload_tag *mdns_env = &mdns_offload;
static u8 mac_src_addr[MAC_ADDR_LEN];
static enum wake_up_source wake_up_flag;
static bool mdns_response_flag;
static u8 reuse_index;
static u32 network_address;
static u32 enable_wakeup_src;

#ifdef OFFLOAD_MDNS_DEBUG
static void mem_dump(char *label, u8 *addr, u16 len)
{
	u16 i;
	u8 *c;

	if (!addr)
		return;

	c = (u8 *)addr;
	printf("label: %s, addr: %p, size: %d:\n", label, addr, len);
	for (i = 0; i < len; i++) {
		printf("%02x ", *(c + i));
		if (((i + 1) & 0x0f) == 0)
			printf("\r\n");
		else if (((i + 1) & 0x07) == 0)
			printf(" ");
	}
	printf("\r\n");
}
#endif

static u32 ip_checksum(const void *vptr, u32 nbytes)
{
	u32 sum;
	u16 oddbyte;
	const u16 *ptr;

	sum = 0;
	ptr = vptr;
	while (nbytes > 1) {
		sum += *ptr++;
		nbytes -= 2;
	}
	if (nbytes == 1) {
		oddbyte = 0;
		((u8 *)&oddbyte)[0] = *(u8 *)ptr;
		((u8 *)&oddbyte)[1] = 0;
		sum += oddbyte;
	}
	sum = (sum >> 16) + (sum & 0xffff);
	sum += (sum >> 16);
	sum = ~sum & 0xffff;

	return sum;
}

void mdns_set_offload_state(bool pre_call, void **pp_data)
{
	if (pre_call)
		*pp_data = &mdns_env->mdns_enable;
}

void mdns_reset_all(bool pre_call, void **pp_data)
{
	(void)pp_data;

	if (pre_call)
		memset(mdns_env, 0, sizeof(struct mdns_offload_tag));
}

void mdns_set_get_record_key(bool pre_call, void **pp_data)
{
	if (pre_call)
		*pp_data = &mdns_env->mdns_record_key;
}

void mdns_add_response(bool pre_call, void **pp_data)
{
	struct mdns_protocol_data *mpd, *tmp_mpd;
	struct match_criteria *mc;
	u8 i, j, k;
	u8 index;
	s8 cover_index = -1;
	u8 *domain_name = NULL;
	u8 *tmp_domain_name = NULL;

	if (pre_call) {
		*pp_data = malloc(sizeof(struct mdns_protocol_data));
		if (!(*pp_data)) {
			mdns_env->mdns_record_key = -1;
			PRINT(MDNS_ERROR, "mdns malloc response data fail\n");
			return;
		}
	} else {
		tmp_mpd = (struct mdns_protocol_data *)*pp_data;
		if (!tmp_mpd) {
			mdns_env->mdns_record_key = -1;
			PRINT(MDNS_ERROR, "mdns response data does not exist\n");
			return;
		}

		for (i = 0; i < MDNS_RESPONSE_MAX; i++) {
			mpd = &mdns_env->responses[i];
			if (!mpd->valid)
				continue;

			for (j = 0; j < mpd->list_len; j++) {
				mc = &mpd->list_criteria[j];
				if (mc->type == MDNS_TYPE_PTR) {
					domain_name = &mpd->raw_offload_packet[0] + mc->offset;
					break;
				}
			}

			for (j = 0; j < tmp_mpd->list_len; j++) {
				mc = &tmp_mpd->list_criteria[j];
				if (mc->type == MDNS_TYPE_PTR) {
					tmp_domain_name = &tmp_mpd->raw_offload_packet[0] +
							mc->offset;
					break;
				}
			}

			if (!tmp_domain_name || !domain_name)
				continue;

			k = 0;
			while ((tmp_domain_name[k] != 0) && (domain_name[k] != 0)) {
				if (tmp_domain_name[k] != domain_name[k])
					break;
				k++;
			}

			if (tmp_domain_name[k] == 0 && domain_name[k] == 0)
				cover_index = i;
		}

		if (cover_index >= 0) {
			index = cover_index;
			PRINT(MDNS_DEBUG, "cover old index: %d\n", cover_index);
		} else {
			for (i = 0; i < MDNS_RESPONSE_MAX; i++) {
				mpd = &mdns_env->responses[i];
				if (!mpd->valid)
					break;
			}

			if (i >= MDNS_RESPONSE_MAX) {
				PRINT(MDNS_DEBUG, "reuse old index: %d\n", reuse_index);
				index = reuse_index;
				reuse_index = (i + 1) % MDNS_RESPONSE_MAX;
			} else {
				PRINT(MDNS_DEBUG, "use new index: %d\n", i);
				index = i;
			}
		}

		PRINT(MDNS_INFO, "add new response, index: %d\n", index);
		mpd = &mdns_env->responses[index];
		memcpy(mpd, tmp_mpd, sizeof(struct mdns_protocol_data));
		PRINT(MDNS_DEBUG, "responses[%d].valid: %d\n", index, mpd->valid);
		mdns_env->mdns_record_key = index;

		if (tmp_mpd)
			free(tmp_mpd);
	}
}

void mdns_remove_response(bool pre_call, void **pp_data)
{
	(void)pp_data;

	if (mdns_env->mdns_record_key < 0 || mdns_env->mdns_record_key >= MDNS_RESPONSE_MAX) {
		PRINT(MDNS_ERROR, "mdns remove response fail because of record_key\n");
		return;
	}

	if (pre_call) {
		PRINT(MDNS_INFO, "remove old response, index: %d\n", mdns_env->mdns_record_key);
		mdns_env->responses[mdns_env->mdns_record_key].valid = false;
	}
}

void mdns_get_reset_hit_count(bool pre_call, void **pp_data)
{
	if (mdns_env->mdns_record_key < 0 || mdns_env->mdns_record_key >= MDNS_RESPONSE_MAX) {
		PRINT(MDNS_ERROR, "mdns get reset hit count fail because of record_key\n");
		return;
	}

	if (pre_call) {
		if (mdns_env->responses[mdns_env->mdns_record_key].hit_counter < 0)
			mdns_env->responses[mdns_env->mdns_record_key].hit_counter = -1;
		*pp_data = &mdns_env->responses[mdns_env->mdns_record_key].hit_counter;
	} else {
		mdns_env->responses[mdns_env->mdns_record_key].hit_counter = 0;
	}
}

void mdns_get_reset_miss_count(bool pre_call, void **pp_data)
{
	if (pre_call) {
		if (mdns_env->miss_counter < 0)
			mdns_env->miss_counter = -1;
		*pp_data = &mdns_env->miss_counter;
	} else {
		mdns_env->miss_counter = 0;
	}
}

void mdns_add_pass_through(bool pre_call, void **pp_data)
{
	u8 index;
	struct mdns_passthrough *mpt;

	if (pre_call) {
		for (index = 0; index < MDNS_PASSTHROUGH_MAX; index++) {
			if (!mdns_env->passthrough[index].valid)
				break;
		}

		if (index < MDNS_PASSTHROUGH_MAX) {
			PRINT(MDNS_INFO, "add new passthrough, index: %d\n", index);
			*pp_data = &mdns_env->passthrough[index];
		} else {
			*pp_data = NULL;
			mdns_env->mdns_passthrough_status = 0;
		}
	} else {
		if (!(*pp_data)) {
			PRINT(MDNS_ERROR, "there is not enough space to add passthrough\n");
			mdns_env->mdns_passthrough_status = 0;
			return;
		}

		mdns_env->mdns_passthrough_status = 1;
		for (index = 0; index < MDNS_PASSTHROUGH_MAX; index++) {
			mpt = &mdns_env->passthrough[index];
			if (mpt->qname_len >= MDNS_QNAME_LENGTH_MAX && *pp_data == mpt) {
				PRINT(MDNS_ERROR, "add invalid passthrough[%d]\n", index);
				mpt->valid = false;
				mdns_env->mdns_passthrough_status = 0;
				break;
			}
		}
	}
}

void mdns_remove_pass_through(bool pre_call, void **pp_data)
{
	u8 index;
	struct mdns_passthrough *tmp_mpt, *mpt;

	if (pre_call) {
		*pp_data = malloc(sizeof(struct mdns_passthrough));
		if (!(*pp_data)) {
			PRINT(MDNS_ERROR, "mdns malloc fail when remove passthrough\n");
			return;
		}
	} else {
		tmp_mpt = (struct mdns_passthrough *)*pp_data;
		if (!tmp_mpt) {
			PRINT(MDNS_ERROR, "there is no memory to save passthrough\n");
			return;
		}

		if (tmp_mpt->qname_len >= MDNS_QNAME_LENGTH_MAX) {
			PRINT(MDNS_ERROR, "the remove passthrough name exceeds the limit\n");
			goto out;
		}

		for (index = 0; index < MDNS_PASSTHROUGH_MAX; index++) {
			mpt = &mdns_env->passthrough[index];
			if (!memcmp(mpt->qname, tmp_mpt->qname, tmp_mpt->qname_len)) {
				mpt->valid = false;
				PRINT(MDNS_INFO, "remove old passthrough, index: %d\n", index);
			}
		}
out:
		if (tmp_mpt)
			free(tmp_mpt);
	}
}

void mdns_set_pass_through_behavior(bool pre_call, void **pp_data)
{
	if (pre_call)
		*pp_data = &mdns_env->passthrough_behavior;
}

void mdns_get_frame_size(bool pre_call, void **pp_data)
{
	if (pre_call)
		*pp_data = &mdns_env->forward_mdns_frame_size;
}

void mdns_get_frame_info(bool pre_call, void **pp_data)
{
	if (mdns_env->forward_mdns_frame_size > 0 && !mdns_env->forward_mdns_frame_info) {
		PRINT(MDNS_ERROR, "not find MDNS request frame\n");
		return;
	}

	if (pre_call) {
		*pp_data = mdns_env->forward_mdns_frame_info;
	} else {
		if (mdns_env->forward_mdns_frame_info) {
			free(mdns_env->forward_mdns_frame_info);
			mdns_env->forward_mdns_frame_info = NULL;
		}
		mdns_env->forward_mdns_frame_size = 0;
	}
}

void mdns_get_pass_through_status(bool pre_call, void **pp_data)
{
	if (pre_call)
		*pp_data = &mdns_env->mdns_passthrough_status;
}

void mdns_set_wakeup_port_num(bool pre_call, void **pp_data)
{
	if (pre_call)
		*pp_data = &mdns_env->wake_up_port_num;
}

void mdns_set_wakeup_port(bool pre_call, void **pp_data)
{
	u8 i, num;
	struct wake_up_port *wpt;

	if (pre_call) {
		PRINT(MDNS_INFO, "wake_up_port_num: %d\n", mdns_env->wake_up_port_num);
		if (0 == mdns_env->wake_up_port_num) {
			PRINT(MDNS_ERROR, "unable to receive wake port\n");
			return;
		}

		*pp_data = malloc(sizeof(struct wake_up_port) * mdns_env->wake_up_port_num);
		if (!(*pp_data)) {
			PRINT(MDNS_ERROR, "mdns malloc fail when set wake ports\n");
			return;
		}
	} else {
		if (!(*pp_data)) {
			PRINT(MDNS_ERROR, "wake ports does not exist\n");
			return;
		}
		memset(mdns_env->wp, 0, sizeof(mdns_env->wp));
		if (mdns_env->wake_up_port_num < MDNS_WAKE_PORT_MAX)
			num = mdns_env->wake_up_port_num;
		else
			num = MDNS_WAKE_PORT_MAX;
		for (i = 0; i < num; i++) {
			wpt = (struct wake_up_port *)*pp_data;
			mdns_env->wp[i].valid = wpt->valid;
			mdns_env->wp[i].proto = wpt->proto;
			mdns_env->wp[i].type = wpt->type;
			mdns_env->wp[i].port = wpt->port;
			PRINT(MDNS_INFO, "add new wake port: %d, proto: %s, type: %s\n",
			      mdns_env->wp[i].port,
			      PROTO_TCP == mdns_env->wp[i].proto ? "TCP" : "UDP",
			      PORT_LOCAL == mdns_env->wp[i].type ? "local" : "remote");
			*pp_data = (u8 *)(*pp_data) + sizeof(struct wake_up_port);
			if (!(*pp_data)) {
				PRINT(MDNS_ERROR, "wake ports[%d] does not exist\n", i);
				return;
			}
		}
	}
}

static s16 mdns_get_query_information(u8 *mdns_pattern, u8 *query_start, u16 len,
				      struct mdns_query *query)
{
	u8 i, j;
	u8 sub_len;
	u16 pos_offset;
	u8 end_pos_offset = 0;
	u8 *end_pos = NULL;
	u8 *domain_name = query_start;

	// get qname
	i = 0;
	while ((domain_name < (mdns_pattern + len)) && (*domain_name != 0)) {
		if (((domain_name + 1) < (mdns_pattern + len)) && ((*domain_name & 0xc0) == 0xc0)) {
			if (!end_pos) {
				end_pos = domain_name + 2;
				end_pos_offset = i + 2;
			}
			pos_offset = (((*domain_name) & 0x3f) << 8) | *(domain_name + 1);
			domain_name = mdns_pattern + pos_offset;
			continue;
		}

		if (i >= MDNS_QNAME_LENGTH_MAX) {
			PRINT(MDNS_WARN, "The length of the domain name exceeds the limit\n");
			break;
		}

		query->qname[i] = *domain_name;
		domain_name++;
		i++;
	}

	// end flag
	if (i >= MDNS_QNAME_LENGTH_MAX)
		query->qname[MDNS_QNAME_LENGTH_MAX - 1] = 0;
	else
		query->qname[i] = 0;

	// display query name
	PRINT(MDNS_DEBUG, "query qname: %s\n", query->qname);
	i = 0;
	while (query->qname[i] != 0) {
		sub_len = query->qname[i];
		if (sub_len + i >= MDNS_QNAME_LENGTH_MAX) {
			PRINT(MDNS_WARN, "the sub_len: %d, exceeds the limit\n", sub_len);
			break;
		}
		i++;
		for (j = 0; j < sub_len; ++j, ++i) {
			if (query->qname[i] == 0)
				break;
		}
	}

	// get qtype
	end_pos = end_pos_offset ? query_start + end_pos_offset : domain_name + 1;
	query->qtype = HTONS(*(u16 *)end_pos);
	end_pos += 2;
	PRINT(MDNS_DEBUG, "query type: %d\n", query->qtype);

	query->data = HTONS(*(u16 *)end_pos);
	end_pos += 2;

	mdns_env->reply_qu = query->b.unicast;
	PRINT(MDNS_DEBUG, "reply_qu: %d\n", mdns_env->reply_qu);

	return end_pos - query_start;
}

static void mdns_check_response(struct mdns_query *query)
{
	u8 i, j, k;
	u8 *domain_name;
	u8 *raw_end;
	u16 pos_offset;
	struct mdns_protocol_data *mpd;

	// check the query with every response
	for (i = 0; i < MDNS_RESPONSE_MAX; i++) {
		if (!mdns_env->responses[i].valid) {
			PRINT(MDNS_DEBUG, "responses[%d] is invalid, ignore it.\n", i);
			continue;
		}

		mpd = &mdns_env->responses[i];
		raw_end = &mpd->raw_offload_packet[0] + mpd->raw_len;
		// check the query with the list_criteria of the responses
		for (j = 0; j < mpd->list_len; j++) {
			PRINT(MDNS_DEBUG, "list_type: %d\n", mpd->list_criteria[j].type);
			if (query->qtype != mpd->list_criteria[j].type &&
			    query->qtype != MDNS_TYPE_ANY)
				continue;

			domain_name = &mpd->raw_offload_packet[0] + mpd->list_criteria[j].offset;
			k = 0;
			PRINT(MDNS_DEBUG, "domain_name: %s\n", domain_name);
			while ((domain_name < raw_end) && (query->qname[k] != 0)) {
				// decompress domain name in responses
				if (((domain_name + 1) < raw_end) &&
				    ((*domain_name & 0xc0) == 0xc0)) {
					pos_offset = ((*domain_name) & 0x3f) << 8 |
							*(domain_name + 1);
					domain_name = &mpd->raw_offload_packet[0] + pos_offset;
					continue;
				}

				// skip case sensitive
				if (uppertolower(query->qname[k]) != uppertolower(*domain_name))
					break;

				domain_name++;
				k++;
			}
			// match name
			if (query->qname[k] == 0) {
				mpd->hit_counter++;
				// set the match responses
				mdns_env->response_match_flag |= (1 << i);
				PRINT(MDNS_DEBUG, "flag: 0x%04x\n", mdns_env->response_match_flag);
				PRINT(MDNS_INFO, "mdns responses[%d] list[%d] matched\n", i, j);
				break;
			}
		}
	}
}

static void mdns_check_passthrough(struct mdns_query *query)
{
	u8 n, i;
	bool match;

	if (mdns_env->passthrough_behavior != PASSTHROUGH_LIST) {
		PRINT(MDNS_WARN, "the passthrough behavior: %d\n", mdns_env->passthrough_behavior);
		return;
	}

	for (i = 0; i < MDNS_PASSTHROUGH_MAX; i++) {
		match = true;
		if (!mdns_env->passthrough[i].valid) {
			PRINT(MDNS_DEBUG, "passthrough[%d] is invalid, ignore it.\n", i);
			continue;
		}

		n = 0;
		while (n < MDNS_QNAME_LENGTH_MAX && query->qname[n] != 0) {
			// skip case sensitive
			if (uppertolower(query->qname[n]) !=
				uppertolower(mdns_env->passthrough[i].qname[n])) {
				match = false;
				break;
			}
			n++;
		}

		if (match) {
			PRINT(MDNS_DEBUG, "MDNS passthrough[%d] matched\n", i);
			mdns_env->passthrough_match_flag |= (1 << i);
			break;
		}
	}
}

static s32 mdns_build_response(u8 *rxframe, u8 *txframe)
{
	struct ipv4_header *ipv4_hdr, *ipv4_hdr_rx;
	struct udp_header *udp;
	struct mdns_pattern *mdns_txframe;
	u8 index;
	u16 offset;
	u16 udp_len, mdns_len, add_len;
	u8 *mdns_start;
	u8 *ip_dst_addr;

	offset = 0;
	ipv4_hdr_rx = (struct ipv4_header *)rxframe;
	ipv4_hdr = (struct ipv4_header *)txframe;
	offset += IPV4_HEADER_LEN;

	udp = (struct udp_header *)(txframe + offset);
	udp->dst_port = HTONS(MDNS_SRC_DEST_PORT);
	udp->src_port = HTONS(MDNS_SRC_DEST_PORT);
	offset += UDP_HDR_LEN;

	mdns_txframe = (struct mdns_pattern *)(txframe + offset);
	mdns_txframe->trans_id = HTONS(0x0000);
	mdns_txframe->flags = HTONS(0x0000);
	mdns_txframe->questions = HTONS(0x0000);
	mdns_txframe->answer_rrs = HTONS(0x0000);
	mdns_txframe->auth_rrs = HTONS(0x0000);
	mdns_txframe->additional_rrs = HTONS(0x0000);

	index = 0;
	mdns_len = 0;
	mdns_start = (u8 *)(txframe + offset);
	while (mdns_env->response_match_flag) {
		if (!(mdns_env->response_match_flag & (1 << index)))
			goto add_index;

		if (mdns_len + mdns_env->responses[index].raw_len >= MDNS_REPLY_DATA_LENGTH_MAX) {
			PRINT(MDNS_WARN, "there is not enough space for response[%d]\n", index);
			break;
		}
		/* If there is still enough space for current response_data,
		 * it should join in the first
		 * the current response_data is not first one
		 */
		if ((u8 *)mdns_start != (u8 *)mdns_txframe) {
			// the first response_data already contains mdns-header
			add_len = mdns_env->responses[index].raw_len -
				sizeof(struct mdns_pattern);
			// update the answer_rrs
			mdns_txframe->answer_rrs =
				HTONS(mdns_env->responses[index].list_len +
				NTOHS(mdns_txframe->answer_rrs));
			memcpy(mdns_start,
			       mdns_env->responses[index].raw_offload_packet +
			       sizeof(struct mdns_pattern), add_len);
			mdns_len += add_len;
			mdns_start += add_len;
		} else {
			// the first response_data
			memcpy(mdns_start,
			       mdns_env->responses[index].raw_offload_packet,
			       mdns_env->responses[index].raw_len);
			mdns_len += mdns_env->responses[index].raw_len;
			mdns_start += mdns_env->responses[index].raw_len;
		}
		mdns_env->response_match_flag &= ~(1 << index);
add_index:
		if (++index >= MDNS_RESPONSE_MAX)
			break;
	}

	//set tid
	mdns_txframe->trans_id = mdns_env->trans_id;

	if (!mdns_len) {
		PRINT(MDNS_ERROR, "not add response data for build frame\n");
		return -1;
	}
	offset += mdns_len;
	udp_len = UDP_HDR_LEN + mdns_len;
	udp->len = HTONS(udp_len);

	///build struct ipv4_header
	mdns_env->reply_iphdr_id++;
	ipv4_hdr->version = 0x4;
	ipv4_hdr->header_len = 0x5;
	ipv4_hdr->tos = 0x00;
	ipv4_hdr->tot_len = HTONS(udp_len + IPV4_HEADER_LEN);
	ipv4_hdr->id = HTONS(mdns_env->reply_iphdr_id);
	ipv4_hdr->frag_off = HTONS(0x0000);
	ipv4_hdr->ttl = 0x00;
	ipv4_hdr->protocol = IPPROTO_UDP;
	ipv4_hdr->checksum = HTONS(0x0000);
	ip_dst_addr = mdns_env->reply_qu ? ipv4_hdr_rx->src_ip_addr : multi_ipv4_ip_dst_addr;
	memcpy(ipv4_hdr->src_ip_addr, ipv4Address, IPV4_ADDR_LEN);
	memcpy(ipv4_hdr->dst_ip_addr, ip_dst_addr, IPV4_ADDR_LEN);

	//UDP checksum
	ipv4_hdr->checksum = udp->len;
	ipv4_hdr->ttl = 0x00;
	udp->checksum = HTONS(0x0000);
	udp->checksum = ip_checksum(((u8 *)udp - 12), udp_len + 12);

	//IPv4 checksum
	ipv4_hdr->checksum = HTONS(0x0000);
	ipv4_hdr->ttl = 0xff;
	ipv4_hdr->checksum = ip_checksum((u8 *)ipv4_hdr, IPV4_HEADER_LEN);

	return offset;
}

static void mdns_queries_reply(u8 *mac_dst, u8 *frame)
{
	u8 *reply;
	s32 reply_len;
	u8 *mac_dst_addr;

	if (!mdns_env->response_match_flag) {
		PRINT(MDNS_WARN, "mdns response match flag is 0\n");
		return;
	}

	reply_len = IPV4_HEADER_LEN + UDP_HDR_LEN + MDNS_REPLY_DATA_LENGTH_MAX;
	reply = (u8 *)malloc(sizeof(u8) * reply_len);
	if (!reply) {
		PRINT(MDNS_ERROR, "mdns malloc response frame fail\n");
		return;
	}

	reply_len = mdns_build_response(frame, reply);
	if (reply_len <= 0) {
		PRINT(MDNS_ERROR, "mdns build response frame fail\n");
		goto out;
	}

#ifdef OFFLOAD_MDNS_DEBUG
	mem_dump("mdns reply", reply, reply_len);
#endif
	mac_dst_addr = mdns_env->reply_qu ? mac_dst : multi_ipv4_mac_dst_addr;
	print_macaddr(MDNS_DEBUG, "mac_dst_addr", mac_dst_addr);
	print_macaddr(MDNS_DEBUG, "mac_src_addr", mac_src_addr);

	PRINT(MDNS_INFO, "send mdns response\n");
	vPackManagerSend(mac_dst_addr, mac_src_addr, TYPE_IPv4, reply, reply_len);

out:
	if (reply)
		free(reply);
}

static void mdns_rxframe_handle(u8 *frame, u16 len)
{
	struct mdns_pattern *mdns;
	struct mdns_query query;
	u16 mdns_flags, questions;
	u16 compress_len, i;
	u8 *mdns_data;

	mdns = (struct mdns_pattern *)frame;

	//Drop response, Only handle query
	mdns_flags = HTONS(mdns->flags);
	if (mdns_flags & MDNS_FLAGS_RESPONSE_BIT)
		return;

#ifdef STATISTICAL_TIME_PROCESS_FRAME
	t2 = timere_read_us();
#endif

	PRINT(MDNS_DEBUG, "mdns query received\n");
#ifdef OFFLOAD_MDNS_DEBUG
	mem_dump("mdns query", frame, len);
#endif

	questions = HTONS(mdns->questions);
	if (questions > MDNS_MAX_QUESTIONS_ALLOWED) {
		PRINT(MDNS_ERROR, "unsupported number of question\n");
		return;
	}

	mdns_data = (u8 *)(mdns + 1);
	mdns_env->response_match_flag = 0;
	mdns_env->passthrough_match_flag = 0;

	for (i = 0; i < questions; i++) {
		compress_len = mdns_get_query_information((u8 *)mdns, mdns_data, len, &query);
		if (compress_len < MDNS_QNAME_LENGTH_MAX) {
			mdns_check_response(&query);
			if (!mdns_env->response_match_flag)
				mdns_check_passthrough(&query);
		}
		mdns_data += compress_len;
	}

#ifdef STATISTICAL_TIME_PROCESS_FRAME
	t3 = timere_read_us();
#endif

	if (mdns_env->response_match_flag) {
		/* match resp frame, build mdns resp frame to response mdns query
		 * in case of the device of query not receive, transmit twice
		 */
		PRINT(MDNS_INFO, "match response successful\n");
		mdns_response_flag = true;
		mdns_env->trans_id = mdns->trans_id;
#ifdef STATISTICAL_TIME_PROCESS_FRAME
	t4 = timere_read_us();
#endif
		return;
	}

	mdns_env->miss_counter++;
	if (mdns_env->passthrough_match_flag) {
		if (!wake_up_flag && !mdns_env->forward_mdns_frame_size) {
			wake_up_flag = WAKE_UP_MDNS_PASSTHROUGH;
			PRINT(MDNS_INFO, "match passthrough_list, mdns wake up\n");
		}
		return;
	}

	PRINT(MDNS_DEBUG, "neither match resp frame nor passthrough_lit, drop\n");
}

static s8 arp_rxframe_handle(u8 *frame, u16 len)
{
	u8 *reply;
	s32 reply_len;
	u8 *mac_dst_addr;
	struct arp *arp_req, *arp_resp;

	(void)len;
	arp_req = (struct arp *)frame;
	print_ipv4addr(MDNS_DEBUG, "recv arp target ip", arp_req->target_ip);
	if (NTOHS(arp_req->hw_type) != 1 ||
	    NTOHS(arp_req->proto_type) != ETHERTYPE_IPV4 ||
	    NTOHS(arp_req->opcode) != ARP_REQUEST ||
	    memcmp(arp_req->target_ip, ipv4Address, IPV4_ADDR_LEN))
		return -1;

	PRINT(MDNS_DEBUG, "recv arp req\n");
	print_ipv4addr(MDNS_DEBUG, "src ip", (u8 *)&arp_req->sender_ip);
	print_ipv4addr(MDNS_DEBUG, "dst ip", (u8 *)&arp_req->target_ip);

	reply_len = ARP_SIZE;
	reply = (u8 *)malloc(sizeof(u8) * reply_len);
	if (!reply)
		return -1;

	arp_resp = (struct arp *)reply;
	arp_resp->hw_type = HTONS(1);
	arp_resp->proto_type = HTONS(ETHERTYPE_IPV4);
	arp_resp->hw_len = MAC_ADDR_LEN;
	arp_resp->proto_len = 4;
	arp_resp->opcode = HTONS(ARP_RESPONSE);
	memcpy(arp_resp->sender_mac, mac_src_addr, MAC_ADDR_LEN);
	memcpy(arp_resp->sender_ip, ipv4Address, IPV4_ADDR_LEN);
	memcpy(arp_resp->target_mac, arp_req->sender_mac, MAC_ADDR_LEN);
	memcpy(arp_resp->target_ip, arp_req->sender_ip, IPV4_ADDR_LEN);

#ifdef OFFLOAD_MDNS_DEBUG
	mem_dump("arp resp", reply, reply_len);
#endif
	mac_dst_addr = arp_req->sender_mac;
	print_macaddr(MDNS_DEBUG, "target_mac", arp_resp->target_mac);
	print_macaddr(MDNS_DEBUG, "sender_mac", arp_resp->sender_mac);
	print_ipv4addr(MDNS_DEBUG, "target_ip", arp_resp->target_ip);
	print_ipv4addr(MDNS_DEBUG, "sender_ip", arp_resp->sender_ip);

	PRINT(MDNS_DEBUG, "send arp response\n");
	vPackManagerSend(mac_dst_addr, mac_src_addr, TYPE_ARP, reply, reply_len);

	if (reply)
		free(reply);
	return 0;
}

static bool wake_up_port_process(u8 proto, u8 type, u16 port)
{
	u8 i;

	for (i = 0; i < MDNS_WAKE_PORT_MAX; i++) {
		if (mdns_env->wp[i].valid &&
		    mdns_env->wp[i].proto == proto &&
		    mdns_env->wp[i].type == type &&
		    mdns_env->wp[i].port == port)
			return true;
	}
	return false;
}

static void tcp_rxframe_handle(u8 *frame, u16 len, enum network_type net_type)
{
	struct tko_tcp_hdr *tcp;
	u16 src_port, dest_port;
	u16 flags;

	if (SAME_LAN != net_type && EXTERN_NET != net_type)
		return;

	tcp = (struct tko_tcp_hdr *)frame;
	src_port = NTOHS(tcp->src_port);
	dest_port = NTOHS(tcp->dst_port);

	PRINT(MDNS_INFO, "src_port: %d, dest_port: %d, len: %d\n", src_port, dest_port, len);
	if (SAME_LAN == net_type && !wake_up_flag &&
	    wake_up_port_process(PROTO_TCP, PORT_LOCAL, dest_port)) {
		flags = NTOHS(tcp->hdrlen_rsvd_flags) & 0x01ff;
		PRINT(MDNS_DEBUG, "tcp flags: 0x%04x\n", flags);
		switch (flags) {
		case TCP_SYN_FLAG:
			wake_up_flag = WAKE_UP_TCP_LOCAL;
			break;
		case TCP_RST_FLAG:
			break;
		case TCP_FIN_ACK_FLAG:
			break;
		default:
			break;
		}
	}

	if (EXTERN_NET == net_type && !wake_up_flag &&
	    wake_up_port_process(PROTO_TCP, PORT_REMOTE, src_port)) {
		flags = NTOHS(tcp->hdrlen_rsvd_flags) & 0x01ff;
		PRINT(MDNS_DEBUG, "tcp flags: 0x%04x\n", flags);
		switch (flags) {
		case TCP_PSH_ACK_FLAG:
			wake_up_flag = WAKE_UP_TCP_REMOTE;
			break;
		default:
			break;
		}
	}

	if ((wake_up_flag == WAKE_UP_TCP_LOCAL ||
	     wake_up_flag == WAKE_UP_TCP_REMOTE) &&
	     enable_wakeup_src & BIT(ETH_WAKEUP_PORT))
		printf("trigger tcp wakeup, net_type: %d, flag: %d, src_port: %d, dest_port: %d\n",
		       net_type, wake_up_flag, src_port, dest_port);
}

static void udp_rxframe_handle(u8 *frame, u16 len, enum network_type net_type)
{
	struct udp_header *udp;
	u16 src_port, dest_port;

	if (SAME_LAN != net_type)
		return;

	udp = (struct udp_header *)frame;
	src_port = NTOHS(udp->src_port);
	dest_port = NTOHS(udp->dst_port);

	PRINT(MDNS_DEBUG, "src_port: %d, dest_port: %d, len: %d\n", src_port, dest_port, len);
	if (MDNS_SRC_DEST_PORT == src_port && MDNS_SRC_DEST_PORT == dest_port)
		mdns_rxframe_handle(frame + UDP_HDR_LEN, len - UDP_HDR_LEN);
}

static u32 ipv4_calc_network_address(const u8 ip[4], const u8 mask[4])
{
	u32 ip32 = (ip[0] << 24) | (ip[1] << 16) | (ip[2] <<  8) | ip[3];
	u32 mask32 = (mask[0] << 24) | (mask[1] << 16) | (mask[2] <<  8) | mask[3];

	return ip32 & mask32;
}

static bool ipv4_is_local_addr(u8 ip[IPV4_ADDR_LEN])
{
	if (10 == ip[0])
		return true; // Class A private address
	else if (172 == ip[0] && ip[1] >= 16 && ip[1] <= 31)
		return true; // Class B private address
	else if (192 == ip[0] && 168 == ip[1])
		return true; // Class C private address
	else
		return false; // Not local area address
}

static enum network_type ipv4_addr_net_type(u8 ip[IPV4_ADDR_LEN])
{
	bool local;

	local = ipv4_is_local_addr(ip);
	if (!local)
		return EXTERN_NET; // External network
	else if (local && (network_address == ipv4_calc_network_address(ip, ipv4Mask)))
		return SAME_LAN; // Same local area network
	else
		return DIFF_LAN; // Different local area network
}

static void ipv4_rxframe_handle(u8 *frame, u16 len)
{
	struct ipv4_header *ipv4_head;
	enum network_type net_type;
	u8 proto;

	ipv4_head = (struct ipv4_header *)frame;
	print_ipv4addr(MDNS_INFO, "src ip", (u8 *)ipv4_head->src_ip_addr);
	print_ipv4addr(MDNS_INFO, "dst ip", (u8 *)ipv4_head->dst_ip_addr);

	net_type = ipv4_addr_net_type(ipv4_head->src_ip_addr);
	PRINT(MDNS_DEBUG, "net_type: %d\n", net_type);
	if (DIFF_LAN == net_type)
		return;

	proto = ipv4_head->protocol;
	PRINT(MDNS_DEBUG, "proto: %d\n", proto);

	switch (proto) {
	case IPPROTO_TCP:
		tcp_rxframe_handle(frame + IPV4_HEADER_LEN, len - IPV4_HEADER_LEN, net_type);
		break;
	case IPPROTO_UDP:
		udp_rxframe_handle(frame + IPV4_HEADER_LEN, len - IPV4_HEADER_LEN, net_type);
		break;
	default:
		break;
	}
}

#ifdef MDNS_IPV6
static void ipv6_rxframe_handle(u8 *frame, u16 len)
{
	struct ipv6_header *ipv6_head;
	enum network_type net_type;
	u8 proto;

	ipv6_head = (struct ipv6_header *)frame;
	print_ipv6addr(MDNS_DEBUG, "src ip", (u8 *)ipv6_head->src_ip_addr);
	print_ipv6addr(MDNS_DEBUG, "dst ip", (u8 *)ipv6_head->dst_ip_addr);

	net_type = SAME_LAN;
	PRINT(MDNS_DEBUG, "net_type: %d\n", net_type);
	if (DIFF_LAN == net_type)
		return;

	proto = ipv6_head->next_header;
	PRINT(MDNS_DEBUG, "proto: %d\n", proto);

	switch (proto) {
	case IPPROTO_TCP:
		tcp_rxframe_handle(frame + IPV6_HEADER_LEN, len - IPV6_HEADER_LEN, net_type);
		break;
	case IPPROTO_UDP:
		udp_rxframe_handle(frame + IPV6_HEADER_LEN, len - IPV6_HEADER_LEN, net_type);
		break;
	default:
		break;
	}
}
#endif

static void set_mac_filter(void)
{
	u32 hash_tbl_sz = (*((u32 *)(ETH_REG_BASE + 0x120)) & GENMASK(25, 24)) >> 24;

	PRINT(MDNS_DEBUG, "hash_tbl_sz: %d\n", hash_tbl_sz);
	if (hash_tbl_sz > 0) {
		// MAC_Packet_Filter
		*((u32 *)(ETH_REG_BASE + 0x8)) |= (1 << 2);
		*((u32 *)(ETH_REG_BASE + 0x8)) |= (1 << 10);
		*((u32 *)(ETH_REG_BASE + 0x8)) |= (1 << 21);

#ifdef MDNS_IPV6
		// MAC_Hash_Table_Reg0
		*((u32 *)(ETH_REG_BASE + 0x10)) |= (1 << 17);
#endif

		// MAC_Hash_Table_Reg1
		*((u32 *)(ETH_REG_BASE + 0x14)) |= (1 << 16);
	} else {
		// MAC_Packet_Filter
		*((u32 *)(ETH_REG_BASE + 0x8)) |= (1 << 4);
	}
}

static bool arp_packet_handler(u8 *dst, u8 *src, u16 type, u8 *payload, u16 length)
{
	PRINT(MDNS_DEBUG, "===== arp =====\n");
	PRINT(MDNS_DEBUG, "wake_up_flag=%d\n", wake_up_flag);
	if (wake_up_flag)
		return false;

	PRINT(MDNS_DEBUG, "eth type: 0x%04x, len=%d\n", type, length);
	print_macaddr(MDNS_DEBUG, "src mac", src);
	print_macaddr(MDNS_DEBUG, "dst mac", dst);
	arp_rxframe_handle(payload, length);

	return true;
}

static void mdns_save_frame(u8 *dst, u8 *src, u16 type, u8 *payload, u16 length)
{
	u16 frame_len;

	frame_len = length + LLC_ETHER_HDR_LEN;
	mdns_env->forward_mdns_frame_info = (u8 *)malloc(sizeof(u8) * frame_len);
	if (!mdns_env->forward_mdns_frame_info)
		return;

	memcpy(mdns_env->forward_mdns_frame_info, dst, MAC_ADDR_LEN);
	memcpy(mdns_env->forward_mdns_frame_info + MAC_ADDR_LEN, src, MAC_ADDR_LEN);
	memcpy(mdns_env->forward_mdns_frame_info + 2 * MAC_ADDR_LEN, &type, 2);
	memcpy(mdns_env->forward_mdns_frame_info + LLC_ETHER_HDR_LEN, payload, length);
	mdns_env->forward_mdns_frame_size = frame_len;
#ifdef OFFLOAD_MDNS_DEBUG
	mem_dump("forward", mdns_env->forward_mdns_frame_info, mdns_env->forward_mdns_frame_size);
#endif
}

static bool ipv4_packet_handler(u8 *dst, u8 *src, u16 type, u8 *payload, u16 length)
{
#ifdef STATISTICAL_TIME_PROCESS_FRAME
	t1 = timere_read_us();
#endif

#ifdef STATISTICAL_TIME_WAKEUP
	wake_up_t1 = timere_read_us();
#endif

#ifdef STATISTICAL_TIME_RX_FRAME
	static u32 rx_cnt;

	rx_cnt++;
	if (rx_cnt == 1000) {
		ts = timere_read_us();
	} else if (rx_cnt == 6000) {
		td = timere_read_us();
		nsec = (td - ts);
		msec = nsec / 1000;
		printf("ts: %d\n", ts);
		printf("td: %d\n", td);
		printf("rx time: %d us, %d ms\n", nsec, msec);
		printf("rx rate: %d frame/s\n", (5000 * 1000 / msec));
		rx_cnt = 0;
		ts = 0;
		td = 0;
		nsec = 0;
		nsec = 0;
	}
#endif

	PRINT(MDNS_DEBUG, "===== ipv4 =====\n");
	PRINT(MDNS_DEBUG, "wake_up_flag=%d\n", wake_up_flag);
	if (wake_up_flag)
		return false;

	PRINT(MDNS_DEBUG, "eth type: 0x%04x, len=%d\n", type, length);
	print_macaddr(MDNS_DEBUG, "src mac", src);
	print_macaddr(MDNS_DEBUG, "dst mac", dst);
	ipv4_rxframe_handle(payload, length);

#ifdef STATISTICAL_TIME_PROCESS_FRAME
	t5 = timere_read_us();
#endif

	if (mdns_response_flag) {
		mdns_queries_reply(src, payload);
		mdns_response_flag = false;
	} else if (wake_up_flag) {
		PRINT(MDNS_INFO, "wake_up_flag: %d\n", wake_up_flag);
#ifdef OFFLOAD_MDNS_DEBUG
		mem_dump("wake up frame", payload, length);
#endif
		if (wake_up_flag == WAKE_UP_MDNS_PASSTHROUGH &&
		    (enable_wakeup_src & BIT(ETH_WAKEUP_MDNS))) {
			mdns_save_frame(dst, src, type, payload, length);
			vETHWakeup(ETH_WAKEUP_MDNS, false);
		} else if ((wake_up_flag == WAKE_UP_TCP_LOCAL ||
			    wake_up_flag == WAKE_UP_TCP_REMOTE) &&
			    enable_wakeup_src & BIT(ETH_WAKEUP_PORT)) {
			vETHWakeup(ETH_WAKEUP_PORT, false);
		} else {
			PRINT(MDNS_INFO, "wake_up_flag: %d, enable_wakeup_src: %d\n",
			      wake_up_flag, enable_wakeup_src);
			wake_up_flag = WAKE_UP_NONE;
		}
#ifdef STATISTICAL_TIME_WAKEUP
		wake_up_t2 = timere_read_us();
		printf("wake_up_t1: %d, wake_up_t2: %d\n", wake_up_t1, wake_up_t2);
		wake_up_t1 = 0;
		wake_up_t2 = 0;
#endif
	}

#ifdef STATISTICAL_TIME_PROCESS_FRAME
	t6 = timere_read_us();
#endif
#ifdef STATISTICAL_TIME_PROCESS_FRAME
	printf("t1: %d, t2: %d, t3: %d\n", t1, t2, t3);
	printf("t4: %d, t5: %d, t6: %d\n", t4, t5, t6);
#endif
	return true;
}

#ifdef MDNS_IPV6
static bool ipv6_packet_handler(u8 *dst, u8 *src, u16 type, u8 *payload, u16 length)
{
	PRINT(MDNS_DEBUG, "===== ipv6 =====\n");
	PRINT(MDNS_DEBUG, "wake_up_flag=%d\n", wake_up_flag);
	if (wake_up_flag)
		return false;

	PRINT(MDNS_DEBUG, "eth type: 0x%04x, len=%d\n", type, length);
	print_macaddr(MDNS_DEBUG, "src mac", src);
	print_macaddr(MDNS_DEBUG, "dst mac", dst);
	ipv6_rxframe_handle(payload, length);

	return true;
}
#endif

#ifdef PRINT_RESPONSES
static void print_responses(void)
{
	struct mdns_protocol_data *mpd;
	struct match_criteria *mc;
	u8 i, j;
	u8 *domain_name;

	for (i = 0; i < MDNS_RESPONSE_MAX; i++) {
		mpd = &mdns_env->responses[i];
		PRINT(MDNS_INFO, "=== responses[%d].valid: %d ===\n", i, mpd->valid);
#ifdef OFFLOAD_MDNS_DEBUG
		mem_dump("responses", mpd->raw_offload_packet, mpd->raw_len);
#endif
		PRINT(MDNS_DEBUG, "responses[%d].list_len: %d\n", i, mpd->list_len);
		for (j = 0; j < mpd->list_len; j++) {
			mc = &mpd->list_criteria[j];
			domain_name = &mpd->raw_offload_packet[0] + mc->offset;
			PRINT(MDNS_DEBUG, "\t criteria[%d].type: %d\n", j, mc->type);
			PRINT(MDNS_DEBUG, "\t criteria[%d].offset: %d\n", j, mc->offset);
			if (mc->type != MDNS_TYPE_PTR)
				continue;
			PRINT(MDNS_INFO, "\t criteria[%d].name: %s\n", j, domain_name);
		}
	}
}
#endif

#ifdef MATCH_FAIL_PASSTH_SUCCESS_TEST
static void passth_wake_up_test(void)
{
	u8 i, j;
	u8 index;
	struct mdns_protocol_data *mpd;
	struct match_criteria *mc;
	struct mdns_passthrough *mpt;
	u8 qname[] = {0x0b, 0x5f, 0x67, 0x6f, 0x6f, 0x67, 0x6c, 0x65, 0x63, 0x61, 0x73, 0x74,
		      0x04, 0x5f, 0x74, 0x63, 0x70,
		      0x05, 0x6c, 0x6f, 0x63, 0x61, 0x6c,
		      0x00}; // "_googlecast._tcp.local"

	mdns_env->passthrough_behavior = PASSTHROUGH_LIST;
	for (i = 0; i < MDNS_RESPONSE_MAX; i++) {
		mpd = &mdns_env->responses[i];
		for (j = 0; j < mpd->list_len; j++) {
			mc = &mpd->list_criteria[j];
			mc->type = MDNS_TYPE_NULL;
		}
	}

	for (index = 0; index < MDNS_PASSTHROUGH_MAX; index++) {
		if (0 == index) {
			mpt = &mdns_env->passthrough[index];
			mpt->valid = true;
			mpt->qname_len = sizeof(qname) / sizeof(u8);
			memcpy(mpt->qname, qname, mpt->qname_len);
		} else {
			mpt->valid = false;
		}
	}
}
#endif

#ifdef MATCH_FAIL_PASSTH_FAIL_TEST
static void not_response_test(void)
{
	u8 i, j;
	struct mdns_protocol_data *mpd;
	struct match_criteria *mc;

	mdns_env->passthrough_behavior = DROP_ALL;
	for (i = 0; i < MDNS_RESPONSE_MAX; i++) {
		mpd = &mdns_env->responses[i];
		for (j = 0; j < mpd->list_len; j++) {
			mc = &mpd->list_criteria[j];
			mc->type = MDNS_TYPE_NULL;
		}
	}
}
#endif

static void check_wake_port(void)
{
	u8 i, flag;
	struct wake_up_port wp_def[] = {
		{1, PROTO_TCP, PORT_LOCAL, 0, 8010},
		{1, PROTO_TCP, PORT_LOCAL, 0, 6465},
		{1, PROTO_TCP, PORT_REMOTE, 0, 5228},
	};

	flag = 0;
	for (i = 0; i < MDNS_WAKE_PORT_MAX; i++) {
		if (mdns_env->wp[i].valid) {
			PRINT(MDNS_INFO, "check wake port: %d, proto: %s, type: %s\n",
			      mdns_env->wp[i].port,
			      PROTO_TCP == mdns_env->wp[i].proto ? "TCP" : "UDP",
			      PORT_LOCAL == mdns_env->wp[i].type ? "local" : "remote");
			flag = 1;
		}
	}
	if (flag)
		return;

	for (i = 0; i < sizeof(wp_def) / sizeof(struct wake_up_port); i++) {
		if (i < MDNS_WAKE_PORT_MAX) {
			mdns_env->wp[i].valid = wp_def[i].valid;
			mdns_env->wp[i].proto = wp_def[i].proto;
			mdns_env->wp[i].type = wp_def[i].type;
			mdns_env->wp[i].port = wp_def[i].port;
			PRINT(MDNS_INFO, "add default wake port: %d, proto: %s, type: %s\n",
			      mdns_env->wp[i].port,
			      PROTO_TCP == mdns_env->wp[i].proto ? "TCP" : "UDP",
			      PORT_LOCAL == mdns_env->wp[i].type ? "local" : "remote");
		}
	}
}

void mdns_start(u32 wakeup_src)
{
	PRINT(MDNS_DEBUG, "mdns start\n");
	wake_up_flag = WAKE_UP_NONE;
	mdns_response_flag = false;
	enable_wakeup_src = wakeup_src;
	reuse_index = 0;

	vMacGetHwAddr(mac_src_addr);
	network_address = ipv4_calc_network_address(ipv4Address, ipv4Mask);
	set_mac_filter();
	check_wake_port();

#ifdef MATCH_FAIL_PASSTH_SUCCESS_TEST
	passth_wake_up_test();
#endif

#ifdef MATCH_FAIL_PASSTH_FAIL_TEST
	not_response_test();
#endif

#ifdef PRINT_RESPONSES
	print_responses();
#endif

	vPackManagerTypeRegister(TYPE_ARP, arp_packet_handler);
	vPackManagerTypeRegister(TYPE_IPv4, ipv4_packet_handler);
#ifdef MDNS_IPV6
	vPackManagerTypeRegister(TYPE_IPv6, ipv6_packet_handler);
#endif
}

void mdns_stop(void)
{
	PRINT(MDNS_DEBUG, "mdns stop\n");
	vPackManagerTypeUnregister(TYPE_ARP, arp_packet_handler);
	vPackManagerTypeUnregister(TYPE_IPv4, ipv4_packet_handler);
#ifdef MDNS_IPV6
	vPackManagerTypeUnregister(TYPE_IPv6, ipv6_packet_handler);
#endif
	wake_up_flag = WAKE_UP_NONE;
	mdns_response_flag = false;
	enable_wakeup_src = 0;
	reuse_index = 0;
}
