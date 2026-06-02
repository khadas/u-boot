/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __AML_STACKPROTECTOR_H__
#define __AML_STACKPROTECTOR_H__

#ifdef __cplusplus
extern "C" {
#endif

void additional_message_hook(void *address);

void __stack_chk_fail(void);

#ifdef __cplusplus
}
#endif

#endif
