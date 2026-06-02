/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __AML_MED_EXT_H__
#define __AML_MED_EXT_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef CONFIG_MEMORY_ERROR_DETECTION
int xCheckMallocNodeIsOver(void *node, size_t size);
int xPortCheckIntegrity(void);
int xPortMemoryScan(void);
#ifdef CONFIG_MEMORY_ERROR_DETECTION_BENCHMARKS
void med_benchmarks(uint32_t nodeNums);
#endif
#endif

#ifdef __cplusplus
}
#endif

#endif //__AML_MED_EXT_H__
