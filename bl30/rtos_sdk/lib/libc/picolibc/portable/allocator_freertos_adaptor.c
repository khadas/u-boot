/*
 * Copyright (c) 2025-2026 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <FreeRTOS.h>

void *malloc(size_t size)
{
    return pvPortMalloc(size);
}

void *calloc(size_t nmemb, size_t size)
{
    return pvPortCalloc(nmemb, size);
}

void *realloc(void *ptr, size_t size)
{
    return pvPortRealloc(ptr, size);
}

void free(void *ptr)
{
    vPortFree(ptr);
}
