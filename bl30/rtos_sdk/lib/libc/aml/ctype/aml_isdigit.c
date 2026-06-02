/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_isdigit.h"
#include <ctype.h>

#undef isdigit

int isdigit(int c)
{
	return(__CTYPE_PTR[c+1] & _N);
}
