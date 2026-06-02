/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "aml_calloc.h"
#include <FreeRTOS.h>

void *calloc(size_t nmemb, size_t size)
{
	size_t total = nmemb * size;
	void *p;

	if (!total)
		return NULL;
	p = pvPortMalloc(total);
	if (!p)
		return NULL;
	return memset(p, 0, total);
}
