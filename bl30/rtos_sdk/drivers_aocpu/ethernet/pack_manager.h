/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef _PACK_MANAGER_H__
#define _PACK_MANAGER_H__

#include <stdint.h>
#include <stdbool.h>
#include "mac.h"

#define __U16_SWAP(x)		((((x) & 0xff) << 8) | (((x) >> 8) & 0xff))
#define HTONS(x)		__U16_SWAP(x)
#define NTOHS(x)		__U16_SWAP(x)

#define TYPE_IPv4		0x0800
#define TYPE_ARP		0x0806
#define TYPE_IPv6		0x86dd

#ifdef __cplusplus
extern "C" {
#endif

typedef bool (*pack_callback)(uint8_t *dst, uint8_t *src, uint16_t type,
			      uint8_t *payload, uint16_t length);

void vPackManagerInit(void);
void vPackManagerDeinit(void);
void vPackManagerTypeRegister(uint16_t type, pack_callback cb);
void vPackManagerTypeUnregister(uint16_t type, pack_callback cb);
void vPackManagerSend(uint8_t *dst, uint8_t *src, uint16_t type, void *payload, int length);

#ifdef __cplusplus
}
#endif

#endif /* _PACK_MANAGER_H__ */
