/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_strlen.h"
#ifdef __ROM_GENERATED__
#define __AML_STRLEN_C__
#include "inner_wrapper_definition.h"
#endif


size_t strlen(const char *s)
{
	int len = 0;

	while (*s++)
		len++;

	return len;
}
