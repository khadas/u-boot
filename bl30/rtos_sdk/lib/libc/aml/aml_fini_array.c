/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_fini_array.h"

extern void (*__fini_array_start[])(void);
extern void (*__fini_array_end[])(void);

void __libc_fini_array(void)
{
	for (void (**p)(void) = __fini_array_end; p != __fini_array_start;) {
		--p;
		(*p)();
	}
}


