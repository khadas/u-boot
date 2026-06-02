/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include <stdio.h>

#define USER_MODE_TASKS 0

#define configUSE_PREEMPTION 1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0
#define configUSE_TICKLESS_IDLE 1
#if (configUSE_TICKLESS_IDLE == 1) && (defined CONFIG_AO_TICKLESS_TIMER_FREQ_SWITCH)
extern inline void vPreSleepProcessing(uint32_t *xModifiableIdleTime);
extern inline void vPostSleepProcessing(uint32_t xExpectedIdleTime);
#define configPRE_SLEEP_PROCESSING(x) vPreSleepProcessing(x)
#define configPOST_SLEEP_PROCESSING(x) vPostSleepProcessing(x)
#endif
#define configSOC_TIMER_AS_TICK 1
#ifdef configSOC_TIMER_AS_TICK
#define configCPU_CLOCK_HZ 1000000 //Use AO RTC TimerA 1us as tick
#else
#ifdef CONFIG_TIMEBASE_MTIME
#define configCPU_CLOCK_HZ 1000000 //Use AO Internal Timer div48 as Tick
#else
#define configCPU_CLOCK_HZ 12000000 //Use AO Internal Timer div4 as Tick
#endif
#endif
#define configTICK_RATE_HZ 50
#define configMAX_PRIORITIES 4
#define configMINIMAL_STACK_SIZE 450
#define configMAX_TASK_NAME_LEN 16
#define configUSE_16_BIT_TICKS 0
#define configIDLE_SHOULD_YIELD 1
#define configUSE_TASK_NOTIFICATIONS 1
#define configUSE_MUTEXES 1
#define configUSE_RECURSIVE_MUTEXES 0
#define configUSE_COUNTING_SEMAPHORES 1
#define configQUEUE_REGISTRY_SIZE 10
#define configUSE_QUEUE_SETS 0
#define configUSE_TIME_SLICING 1
#define configUSE_NEWLIB_REENTRANT 0
#define configENABLE_BACKWARD_COMPATIBILITY 0
#define configNUM_THREAD_LOCAL_STORAGE_POINTERS 5

/* Memory allocation related definitions. */
#define configSUPPORT_STATIC_ALLOCATION 0
#define configSUPPORT_DYNAMIC_ALLOCATION 1
#define configTOTAL_HEAP_SIZE (30 * 1024)
#define configAPPLICATION_ALLOCATED_HEAP 0

/* Hook function related definitions. */
#define configUSE_IDLE_HOOK 0
#define configUSE_TICK_HOOK 0
#define configCHECK_FOR_STACK_OVERFLOW 2
#define configUSE_MALLOC_FAILED_HOOK 1
#define configUSE_DAEMON_TASK_STARTUP_HOOK 0

/* Run time and task stats gathering related definitions. */
#define configGENERATE_RUN_TIME_STATS 0
#define configUSE_TRACE_FACILITY 0
#define configUSE_STATS_FORMATTING_FUNCTIONS 0

/* Co-routine related definitions. */
#define configUSE_CO_ROUTINES 0
#define configMAX_CO_ROUTINE_PRIORITIES 1

/* Software timer related definitions. */
#define configUSE_TIMERS 1
#define configTIMER_TASK_PRIORITY 1
#define configTIMER_QUEUE_LENGTH 10
#define configTIMER_TASK_STACK_DEPTH configMINIMAL_STACK_SIZE

/* Interrupt nesting behavior configuration. */
#define configKERNEL_INTERRUPT_PRIORITY 1
#define configMAX_SYSCALL_INTERRUPT_PRIORITY 6
#define configMAX_API_CALL_INTERRUPT_PRIORITY 6

#define configSTICK_MEM_SIZE 128
#define configDEFAULT_HEAP_ADDR 0x10000000
#define configDEFAULT_HEAP_SIZE (32 * 1024 - configSTICK_MEM_SIZE)
#define configSTICK_MEM_ADDR (configDEFAULT_HEAP_ADDR + configDEFAULT_HEAP_SIZE)

/*
 * 1. pdMS_TO_TICKS would not overflow if setting value is less than
 *    4,294,967,295 ms (49.7 days, need 32-bit input).
 * 2. pdMS_TO_TICKS could support max setting value of 85,899,345,900 ms
 *    (994 days, need 64-bit input) when configTICK_RATE_HZ is 50.
 */
#define pdMS_TO_TICKS(xTimeInMs) \
	((TickType_t)((uint64_t)(xTimeInMs) * (TickType_t)configTICK_RATE_HZ / 1000))

#define portCRITICAL_NESTING_IN_TCB 1

void vAssertCalled(const char *pcFileName, uint32_t ulLine);
/* Define to trap errors during development. */
#define configASSERT(x) do { if ((x) == 0) vAssertCalled(__FILE__, __LINE__); } while (0)

/* FreeRTOS MPU specific definitions. */
//#define configINCLUDE_APPLICATION_DEFINED_PRIVILEGED_FUNCTIONS 0

/* Optional functions - most linkers will remove unused functions anyway. */
#define INCLUDE_vTaskPrioritySet 1
#define INCLUDE_uxTaskPriorityGet 1
#define INCLUDE_vTaskDelete 1
#define INCLUDE_vTaskSuspend 1
#define INCLUDE_xResumeFromISR 1
#define INCLUDE_vTaskDelayUntil 1
#define INCLUDE_vTaskDelay 1
#define INCLUDE_xTaskGetSchedulerState 1
#define INCLUDE_xTaskGetCurrentTaskHandle 1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_xTaskGetIdleTaskHandle 1
#define INCLUDE_eTaskGetState 0
#define INCLUDE_xEventGroupSetBitFromISR 1
#define INCLUDE_xTimerPendFunctionCall 1
#define INCLUDE_xTaskAbortDelay 0
#define INCLUDE_xTaskGetHandle 1
#define INCLUDE_xTaskResumeFromISR 1

/* A header file that defines trace macro can be included here. */

#endif /* FREERTOS_CONFIG_H */
