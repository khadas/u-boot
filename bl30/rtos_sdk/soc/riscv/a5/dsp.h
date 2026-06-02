/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef _DSP_H_
#define _DSP_H_

#ifdef __cplusplus
extern "C" {
#endif

void vDSPVadWakeupInit(void);
void vDSPVadWakeupDeinit(void);
void vDSP_suspend(uint32_t st_f);
void vDSP_resume(uint32_t st_f);
extern uint32_t get_reason_flag(void);

#ifdef __cplusplus
}
#endif
#endif
