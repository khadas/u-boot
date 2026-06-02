/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __SW_BUSINESS_H__
#define __SW_BUSINESS_H__

#include "FreeRTOS.h"
#include "task.h"

void sw_business_process(void);
void aocpu_bringup_finished(void);
void vApplicationIdleHook(void);
void vApplicationMallocFailedHook(void);
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName);
void additional_message_hook(void *address);

#endif
