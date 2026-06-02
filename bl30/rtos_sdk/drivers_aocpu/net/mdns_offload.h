/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __MDNS_OFFLOAD_H__
#define __MDNS_OFFLOAD_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

/********************* Marco define *********************/
//#define OFFLOAD_MDNS_DEBUG
//#define PRINT_RESPONSES
//#define STATISTICAL_TIME_RX_FRAME
//#define STATISTICAL_TIME_PROCESS_FRAME
//#define STATISTICAL_TIME_WAKEUP
//#define MATCH_FAIL_PASSTH_SUCCESS_TEST  // wake up host
//#define MATCH_FAIL_PASSTH_FAIL_TEST     // not response
//#define MDNS_IPV6

#define __PACKED __packed

#ifndef NULL
#define NULL  ((void *)0)
#endif

// Debug definitions
#define MDNS_NONE                         0
#define MDNS_ERROR                        1
#define MDNS_WARN                         2
#define MDNS_INFO                         3
#define MDNS_DEBUG                        4
#define MDNS_LEVEL_MAX                    5
#define MDNS_LEVEL                        MDNS_NONE

#define PRINT_PREFIX "[mdns_offload]"
static const char *str_level[MDNS_LEVEL_MAX] = {"NONE", "ERROR", "WARN", "INFO", "DEBUG"};

#define PRINT(level, format, ...) \
do { \
	if ((level) > MDNS_NONE && (level) <= MDNS_LEVEL) \
		printf("%s %s: " format, PRINT_PREFIX, str_level[level], ##__VA_ARGS__); \
} while (0)

#ifdef MDNS_IPV6
#define ADDRV6 "%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x"
#endif

// Ethernet definitions
#define ETHERTYPE_IPV4                     0x0800
#define ETHERTYPE_IPV6                     0x86dd
#define LLC_ETHER_HDR_LEN                  14
#define MAC_ADDR_LEN                       6

// ARP definitions
#define ARP_SIZE                           28
#define ARP_REQUEST                        0x0001
#define ARP_RESPONSE                       0x0002

// IP definitions
#define IPV4_HEADER_LEN                    20
#define IPV4_ADDR_LEN                      4
#ifdef MDNS_IPV6
#define IPV6_HEADER_LEN                    40
#define IPV6_ADDR_LEN                      16
#endif

// UDP definitions
#define UDP_HDR_LEN                        8

// TCP definitions
#define TCP_FIN_FLAG                       0x0001
#define TCP_SYN_FLAG                       0x0002
#define TCP_RST_FLAG                       0x0004
#define TCP_PSH_FLAG                       0x0008
#define TCP_ACK_FLAG                       0x0010
#define TCP_FIN_ACK_FLAG                   0x0011
#define TCP_PSH_ACK_FLAG                   0x0018

// MDNS definitions
// The maximum number of questions
#define MDNS_MAX_QUESTIONS_ALLOWED  64
// The maximum number of passthrough that can be added
#define MDNS_PASSTHROUGH_MAX               1
// The maximum number of response data that can be added
#define MDNS_RESPONSE_MAX                  3
// the maximum number of Answer RRs every response data
#define MDNS_LIST_CRITERIA_MAX             8
// the maximum length of domain name defineded in aocpu is 80.
// the maximum length of domain name is 255, the subdomain is 63
// reference: https://www.rfc-editor.org/rfc/rfc1035.html (2.3.4.Size limits)
#define MDNS_QNAME_LENGTH_MAX              80
// the MDNS fix port
#define MDNS_SRC_DEST_PORT                 5353
// MDNS_FLAGS_RESPONSE bit
#define MDNS_FLAGS_RESPONSE_BIT            ((u16)0x8000)
#define MDNS_RAW_DATA_LENGTH_MAX           492
#define MDNS_REPLY_DATA_LENGTH_MAX         (MDNS_RAW_DATA_LENGTH_MAX * MDNS_RESPONSE_MAX)
#define MDNS_WAKE_PORT_MAX                 6

/********************* inline function define *********************/
static inline u8 uppertolower(u8 c)
{
	return (c >= 'A' && c <= 'Z') ? c + 32 : c;
}

static inline void print_macaddr(u8 level, char *label, u8 *a)
{
	PRINT(level, "%s: %02x:%02x:%02x:%02x:%02x:%02x\n", label,
	      a[0], a[1], a[2], a[3], a[4], a[5]);
}

static inline void print_ipv4addr(u8 level, char *label, u8 *a)
{
	PRINT(level, "%s: %d.%d.%d.%d\n", label, a[0], a[1], a[2], a[3]);
}

#ifdef MDNS_IPV6
static inline void print_ipv6addr(u8 level, char *label, u8 *a)
{
	PRINT(level, "%s: " ADDRV6 "\n", label,
	      a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7],
	      a[8], a[9], a[10], a[11], a[12], a[13], a[14], a[15]);
}
#endif

/********************* enum define *********************/
// Standard well-defined IP protocols.
enum ip_proto {
	IPPROTO_TCP = 6,        /* Transmission Control Protocol */
	IPPROTO_UDP = 17,       /* User Datagram Protocol */
};

enum passthrough_behavior_enum {
	// All the queries are forwarded to the system without any modification
	FORWARD_ALL,
	// All the queries are dropped.
	DROP_ALL,
	// Only the queries present in the passthrough list are forwarded
	// to the system without any modification.
	PASSTHROUGH_LIST,
};

enum mdns_type_enum {
	// a host address
	MDNS_TYPE_A = 1,
	// an authoritative name server
	MDNS_TYPE_NS = 2,
	// a mail destination (Obsolete - use MX)
	MDNS_TYPE_MD = 3,
	// a mail forwarder (Obsolete - use MX)
	MDNS_TYPE_MF = 4,
	// the canonical name for an alias
	MDNS_TYPE_CNAME = 5,
	// marks the start of a zone of authority
	MDNS_TYPE_SOA = 6,
	// a mailbox domain name (EXPERIMENTAL)
	MDNS_TYPE_MB = 7,
	// a mail group member (EXPERIMENTAL)
	MDNS_TYPE_MG = 8,
	// a mail rename domain name (EXPERIMENTAL)
	MDNS_TYPE_MR = 9,
	// a null RR (EXPERIMENTAL)
	MDNS_TYPE_NULL = 10,
	// a well known service description
	MDNS_TYPE_WKS = 11,
	// a domain name pointer
	MDNS_TYPE_PTR = 12,
	// host information
	MDNS_TYPE_HINFO = 13,
	// mailbox or mail list information
	MDNS_TYPE_MINFO = 14,
	// mail exchange
	MDNS_TYPE_MX = 15,
	// text strings
	MDNS_TYPE_TXT = 16,

	// type ANY
	MDNS_TYPE_ANY = 255,
};

enum wp_proto {
	PROTO_TCP = 0,
	PROTO_UDP = 1,
};

enum wp_type {
	PORT_LOCAL = 0,
	PORT_REMOTE = 1,
};

enum wake_up_source {
	WAKE_UP_NONE = 0,
	WAKE_UP_TCP_LOCAL = 1,
	WAKE_UP_TCP_REMOTE = 2,
	WAKE_UP_MDNS_PASSTHROUGH = 3,
};

enum network_type {
	SAME_LAN = 0,
	DIFF_LAN = 1,
	EXTERN_NET = 2,
};
/********************* struct define *********************/
struct arp {
	u16 hw_type;
	u16 proto_type;
	u8 hw_len;
	u8 proto_len;
	u16 opcode;
	u8 sender_mac[MAC_ADDR_LEN];
	u8 sender_ip[IPV4_ADDR_LEN];
	u8 target_mac[MAC_ADDR_LEN];
	u8 target_ip[IPV4_ADDR_LEN];
} __PACKED;

struct ipv4_header {
	/*change to big edian for network bit*/
	u8 header_len:4,
		version:4;
	u8 tos;
	u16 tot_len;
	u16 id;
	u16 frag_off;
	u8 ttl;
	u8 protocol;
	u16 checksum;
	u8 src_ip_addr[IPV4_ADDR_LEN];
	u8 dst_ip_addr[IPV4_ADDR_LEN];
} __PACKED;

#ifdef MDNS_IPV6
struct ipv6_header {
	/*change to big edian for network bit*/
	u8 priority:4,
		version:4;
	u8 flow_label[3];
	u16 payload_length;
	u8 next_header;
	u8 hop_limit;
	u8 src_ip_addr[IPV6_ADDR_LEN];
	u8 dst_ip_addr[IPV6_ADDR_LEN];
} __PACKED;
#endif

struct tko_tcp_hdr {
	u16 src_port;          /* Source Port Address */
	u16 dst_port;          /* Destination Port Address */
	u32 seq_num;           /* TCP Sequence Number */
	u32 ack_num;           /* TCP Sequence Number */
	u16 hdrlen_rsvd_flags; /* Header length, reserved bits and flags */
	u16 tcp_win;           /* TCP window */
	u16 chksum;            /* Segment checksum with pseudoheader */
	u16 urg_ptr;           /* Points to seq-num of byte following urg data */
} __PACKED;

struct udp_header {
	u16 src_port;
	u16 dst_port;
	u16 len;
	u16 checksum;
} __PACKED;

struct mdns_pattern {
	u16 trans_id;
	u16 flags;
	u16 questions;
	u16 answer_rrs;
	u16 auth_rrs;
	u16 additional_rrs;
} __PACKED;

struct mdns_query {
	u8 qname[MDNS_QNAME_LENGTH_MAX];
	u16 qtype;
	union {
		u16 data;
		struct {
			u16 qclass     : 15;
			u16 unicast    : 1;
		} b;
	};
} __PACKED;

// Structure containing the parameters of the wake_up_port.
struct wake_up_port {
	u8 valid: 1;
	u8 proto: 1;
	u8 type: 1;
	u8 reserved: 5;
	u16 port;
};

// Structure containing the parameters of the match_criteria.
struct match_criteria {
	// the type of current query
	u16 type; // 255 is "ANY"
	// the offset of current query in response data
	u16 offset;
};

// Structure containing the parameters and status of the mdns_protocol_data.
struct mdns_protocol_data {
	/* WORD1 */
	// the hit counter, it increases if wifi receive match mdns
	s32 hit_counter;
	/* WORD2 */
	// protocol data is valid
	u8 valid;
	// the number of match_criteria
	u8 list_len;
	// the length of raw_offload_packet
	u16 raw_len;
	/* WORD3 */
	u16 web_port;
	u16 srv_port;
	/* WORD4 */
	struct match_criteria list_criteria[MDNS_LIST_CRITERIA_MAX];
	u8 raw_offload_packet[MDNS_RAW_DATA_LENGTH_MAX];
};

// Structure containing the parameters and status of the mdns_passthrough.
struct mdns_passthrough {
	/* WORD1 */
	// passthrough is valid
	u8 valid;
	// passthrough name len
	u8 qname_len;
	// the passthrough domain name
	u8 qname[MDNS_QNAME_LENGTH_MAX];
};

// Structure containing the parameters and status of the mdns_offload_tag.
struct mdns_offload_tag {
	/* WORD1 */
	// the miss counter, it increases if all response data do not match
	s32 miss_counter;
	/* WORD2 */
	// the record key of response data
	s32 mdns_record_key;
	/* WORD3 */
	u16 reply_iphdr_id;
	u16 trans_id;
	/* WORD4 */
	// response match flag, the width should be bigger than MDNS_RESPONSE_MAX
	u16 response_match_flag;
	// passthrough match flag, the width should be bigger than MDNS_PASSTHROUGH_MAX
	u16 passthrough_match_flag;
	/* WORD5 */
	u16 forward_mdns_frame_size;
	u8 passthrough_behavior;
	u8 *forward_mdns_frame_info;
	/* WORD6 */
	u8 wake_up_port_num;
	bool mdns_enable;
	bool mdns_passthrough_status;
	bool reply_qu;
	// the array of wake up port
	struct wake_up_port wp[MDNS_WAKE_PORT_MAX];
	// the array of passthrough data str
	struct mdns_passthrough passthrough[MDNS_PASSTHROUGH_MAX];
	// the array of response data str
	struct mdns_protocol_data responses[MDNS_RESPONSE_MAX];
};

/****** function declaration ******/
void mdns_start(u32 wakeup_src);
void mdns_stop(void);
void mdns_set_offload_state(bool pre_call, void **pp_data);
void mdns_reset_all(bool pre_call, void **pp_data);
void mdns_set_get_record_key(bool pre_call, void **pp_data);
void mdns_add_response(bool pre_call, void **pp_data);
void mdns_remove_response(bool pre_call, void **pp_data);
void mdns_get_reset_hit_count(bool pre_call, void **pp_data);
void mdns_get_reset_miss_count(bool pre_call, void **pp_data);
void mdns_add_pass_through(bool pre_call, void **pp_data);
void mdns_remove_pass_through(bool pre_call, void **pp_data);
void mdns_set_pass_through_behavior(bool pre_call, void **pp_data);
void mdns_get_frame_size(bool pre_call, void **pp_data);
void mdns_get_frame_info(bool pre_call, void **pp_data);
void mdns_get_pass_through_status(bool pre_call, void **pp_data);
void mdns_set_wakeup_port_num(bool pre_call, void **pp_data);
void mdns_set_wakeup_port(bool pre_call, void **pp_data);

#ifdef __cplusplus
}
#endif

#endif
