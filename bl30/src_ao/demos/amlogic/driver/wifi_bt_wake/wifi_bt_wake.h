/*
 * Copyright (C)2018 Amlogic, Inc. All rights reserved.
 *
 * All information contained herein is Amlogic confidential.
 *
 * This software is provided to you pursuant to Software License Agreement
 * (SLA) with Amlogic Inc ("Amlogic"). This software may be used
 * only in accordance with the terms of this agreement.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification is strictly prohibited without prior written permission from
 * Amlogic.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef __WIFI_BT_WAKE_H__
#define __WIFI_BT_WAKE_H__

#ifdef __cplusplus
extern "C" {
#endif

/* debug log switch */
#define DBG_IO false

#ifndef UNUSED
#define UNUSED(x) ((void)x)
#endif

#ifndef INFO
#define INFO(fmt, args...) printf(fmt "\n", ##args)
#endif

#ifndef DBG

#define DBG(fmt, args...) \
do { \
	if (DBG_IO) { \
		printf(fmt "\n", ##args); \
	} \
} while (0)

#endif

#define BT_IDX_AML          0x01
#define BT_IDX_QCA6174      0x02
#define BT_IDX_RTL          0x03
#define BT_IDX_MTK          0x04

void wifi_bt_wakeup_init(void);
void wifi_bt_wakeup_deinit(void);
void register_bt_rpc_callback(void);
unsigned int get_bt_mod_idx(void);

#ifdef __cplusplus
}
#endif

#endif
