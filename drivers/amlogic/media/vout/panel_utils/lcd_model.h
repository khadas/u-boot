/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#ifndef _LCD_MODEL_H_
#define _LCD_MODEL_H_

#define PANEL_ERR(idx, fmt, ...)   printf("[PANEL:%d](err) " fmt "\n", idx, ##__VA_ARGS__)
#define PANEL_PR(idx, fmt, ...)    printf("[PANEL:%d] " fmt "\n", idx, ##__VA_ARGS__);

#endif
