/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_islower.h"
#include <ctype.h>

#undef islower

int islower(int c)
{
	return ((__CTYPE_PTR[c+1] & (_U|_L)) == _L);
}
