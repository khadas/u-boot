/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __AML_PORTABLE_EXT_H__
#define __AML_PORTABLE_EXT_H__

#include <stdint.h>
#if defined(CONFIG_ARM64) || defined(CONFIG_ARM)
#include "soc_misc.h"
#endif

#ifndef portIRQ_SAVE
#define portIRQ_SAVE(a)		((void)(a))
#endif

#ifndef portIRQ_RESTORE
#define portIRQ_RESTORE(a)	((void)(a))
#endif

/* Converts a time in ticks to a time in milliseconds.  This macro can be
 * overridden by a macro of the same name defined in FreeRTOSConfig.h in case the
 * definition here is not suitable for your application. */
#ifndef pdTICKS_TO_MS
    #define pdTICKS_TO_MS( xTimeInTicks )    ( ( TickType_t ) ( ( ( uint64_t ) ( xTimeInTicks ) * ( uint64_t ) 1000U ) / ( uint64_t ) configTICK_RATE_HZ ) )
#endif

void vPortAddIrq(uint32_t irq_num);

void vPortRemoveIrq(uint32_t irq_num);

void vPortReleaseAllIrq(void);

unsigned int xPortIsIsrContext(void);

void *pvPortRealloc(void *ptr, size_t size);

#endif
