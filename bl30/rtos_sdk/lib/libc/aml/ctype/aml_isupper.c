/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_isupper.h"
#include <ctype.h>

#undef isupper

int isupper(int c)
{
	return ((__CTYPE_PTR[c+1] & (_U|_L)) == _U);
}
