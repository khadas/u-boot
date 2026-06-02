/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef _LSCRIPT_H_
#define _LSCRIPT_H_

#define configMEM_START 0xf3c00000
#define configMEM_LEN (100 * 1024)
// pad does not support eth and mdns
//#define configDMA_BUFFER_START (configMEM_START + configMEM_LEN)
//#define configDMA_BUFFER_LEN (8 * 1024)

#define configTextRam	 (0x10007c00)
#define configTextRamLEN	(896)

#endif
