/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_isspace.h"
#include <ctype.h>

#undef isspace

int isspace(int c)
{
	return(__CTYPE_PTR[c+1] & _S);
}
