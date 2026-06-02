/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __DDR_H__
#define __DDR_H__

#include <stdint.h>

void _udelay(uint32_t delay_us);

void vDDR_suspend(uint32_t st_f);

void vDDR_resume(uint32_t st_f);

void dram_suspend_asr(void);

void dram_resume_asr(void);
#endif
