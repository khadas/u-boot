/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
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
