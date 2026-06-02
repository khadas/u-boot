/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_impure.h"

#ifndef __ATTRIBUTE_IMPURE_PTR__
#define __ATTRIBUTE_IMPURE_PTR__
#endif


#define AML_REENT_INIT { \
	._errno = 0 \
}


static struct _reent  aml_impure_data = AML_REENT_INIT;
struct _reent *_impure_ptr = &aml_impure_data;

void _reclaim_reent(struct _reent *reent_ptr)
{
	/* do nothing now */
	(void)reent_ptr;
}
