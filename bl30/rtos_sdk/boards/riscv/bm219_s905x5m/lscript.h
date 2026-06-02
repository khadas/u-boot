/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef _LSCRIPT_H_
#define _LSCRIPT_H_

#define configMEM_START 0xf7018000

#ifdef CONFIG_BL30_LOG_SAVE
#define configMEM_LEN (83 * 1024)
#define configBL30_LOG_BUFFER_START (configMEM_START + configMEM_LEN)
#define configBL30_LOG_BUFFER_LEN (1 * 1024)
#define configDMA_BUFFER_START (configBL30_LOG_BUFFER_START + configBL30_LOG_BUFFER_LEN)
#else
#define configMEM_LEN (84 * 1024)
#define configDMA_BUFFER_START (configMEM_START + configMEM_LEN)
#endif

#define configDMA_BUFFER_LEN (8 * 1024)

#endif
