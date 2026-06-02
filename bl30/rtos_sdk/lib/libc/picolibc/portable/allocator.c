/*
 * Copyright (c) 2025-2026 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <malloc.h>
#include <FreeRTOS.h>
#include <task.h>

extern char _os_heap_start[];
extern char _os_heap_len[];

void *sbrk(int incr)
{
    static char *cur = _os_heap_start;
    char *prev = cur;

    if ((cur + incr) > (_os_heap_start + (uintptr_t)_os_heap_len))
        return (void *)-1;

    cur += incr;

    return prev;
}

void * pvPortMalloc( size_t xWantedSize )
{
    return malloc(xWantedSize);
}

void vPortFree( void * pv )
{
    free(pv);
}

void * pvPortCalloc( size_t xNum, size_t xSize )
{
    return calloc(xNum, xSize);
}

size_t xPortGetFreeHeapSize( void )
{
    return mallinfo().fordblks;
}

size_t xPortGetMinimumEverFreeHeapSize( void )
{
    /* Not supported */
    return 0;
}

#if CONFIG_ARM64
void *early_reserve_pages(size_t xWantedSize)
{
}
#endif
