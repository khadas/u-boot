/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __MAILBOX_PL_H__
#define __MAILBOX_PL_H__

#include "common.h"
#include "mailbox_soc.h"

#if (configMAX_PRIORITIES < 2)
#error configMAX_PRIORITIES should no less than 3
#endif

#define MHU_MB_TASK_PRIORITIES (configMAX_PRIORITIES - 1)

#endif
