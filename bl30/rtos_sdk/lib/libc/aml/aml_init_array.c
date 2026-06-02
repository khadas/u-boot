/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_init_array.h"

extern void (*__preinit_array_start[])(void);
extern void (*__preinit_array_end[])(void);
extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

void __libc_init_array(void)
{
	for (void (**p)(void) = __preinit_array_start; p != __preinit_array_end; ++p) {
		(*p)();
	}
	for (void (**p)(void) = __init_array_start; p != __init_array_end; ++p) {
		(*p)();
	}
}

