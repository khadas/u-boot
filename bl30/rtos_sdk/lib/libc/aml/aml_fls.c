/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_fls.h"

#include <FreeRTOS.h>

int fls(unsigned int x)
{
	int index = 1;

	if (x == 0)
		return 0;

	while ((x & 1) == 0) {
		x >>= 1;
		index++;
	}

	return index;
}
