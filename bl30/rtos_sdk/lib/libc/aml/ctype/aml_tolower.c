/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_tolower.h"
#include <ctype.h>

#undef tolower

int tolower(int c)
{
	return isupper(c) ? (c) - 'A' + 'a' : c;
}
