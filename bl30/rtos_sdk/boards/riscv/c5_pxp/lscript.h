/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef _LSCRIPT_H_
#define _LSCRIPT_H_

#define configMEM_START 0xf3c00000
#ifdef CONFIG_AOCPU_PSO
#define PSO_AREA_SIZE 512
#define configMEM_LEN (100 * 1024 - PSO_AREA_SIZE)
#else
#define configMEM_LEN (100 * 1024)
#endif

#endif
