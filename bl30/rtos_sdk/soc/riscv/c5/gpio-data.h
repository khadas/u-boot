/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * platform related header file
 */

#ifndef _MESON_C5_GPIO_H_
#define _MESON_C5_GPIO_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "register.h"
#define GPIO_NUM_MAX 157 /*actual numbers of pins*/
#define BANK_NUM_MAX 14 /*numbers of gpio bank*/
#define IRQ_REG_NUM 8 /* numbers of irq relative reg*/

#define GPIO_INVALID 0xffff
#define GPIOH_8		GPIO_INVALID
#define GPIOH_7		GPIO_INVALID
#define GPIOH_6		GPIO_INVALID
#define GPIO_AO_IRQ_BASE PADCTRL_GPIOAO_IRQ_CTRL0
#define GPIO_AO_EXT_IRQ_NUM	13

/*0-31*/
#define	GPIOMCLK_0		0
#define	GPIOMCLK_1		1
#define	GPIOMCLK_2		2
#define	GPIOMCLK_3		3

/*32-63*/
#define	GPIOX_0			32
#define	GPIOX_1			33
#define	GPIOX_2			34
#define	GPIOX_3			35
#define	GPIOX_4			36
#define	GPIOX_5			37
#define	GPIOX_6			38
#define	GPIOX_7			39
#define	GPIOX_8			40
#define	GPIOX_9			41
#define	GPIOX_10		42
#define	GPIOX_11		43
#define	GPIOX_12		44
#define	GPIOX_13		45

/*64-95*/
#define	GPIOADC_0		64
#define	GPIOADC_1		65
#define	GPIOADC_2		66
#define	GPIOADC_3		67
#define	GPIOADC_4		68
#define	GPIOADC_5		69
#define	GPIOADC_6		70
#define	GPIOADC_7		71

/*96-127 */
#define	GPIOE_0			96
#define	GPIOE_1			97
#define	GPIOE_2			98
#define	GPIOE_3			99
#define	GPIOE_4			100
#define	GPIOE_5			101
#define	GPIOE_6			102
#define	GPIOE_7			103

/*128-159 */
#define	GPIOD_0			128
#define	GPIOD_1			129
#define	GPIOD_2			130
#define	GPIOD_3			131
#define	GPIOD_4			132
#define	GPIOD_5			133
#define	GPIOD_6			134
#define	GPIOD_7			135
#define	GPIOD_8			136
#define	GPIOD_9			137
#define	GPIOD_10		138
#define	GPIOD_11		139

/* 160-191 */
#define	GPIOA_0			160
#define	GPIOA_1			161
#define	GPIOA_2			162
#define	GPIOA_3			163
#define	GPIOA_4			164
#define	GPIOA_5			165
#define	GPIOA_6			166

/* 192- 223 */
#define	GPIODSI_0		192
#define	GPIODSI_1		193
#define	GPIODSI_2		194
#define	GPIODSI_3		195
#define	GPIODSI_4		196
#define	GPIODSI_5		197
#define	GPIODSI_6		198
#define	GPIODSI_7		199
#define	GPIODSI_8		200
#define	GPIODSI_9		201

/* 224- 255*/
#define	GPIOC_0			224
#define	GPIOC_1			225
#define	GPIOC_2			226
#define	GPIOC_3			227
#define	GPIOC_4			228
#define	GPIOC_5			229
#define	GPIOC_6			230
#define	GPIOC_7			231

/* 256- 287*/
#define	GPIOB_0			256
#define	GPIOB_1			257
#define	GPIOB_2			258
#define	GPIOB_3			259
#define	GPIOB_4			260
#define	GPIOB_5			261
#define	GPIOB_6			262
#define	GPIOB_7			263
#define	GPIOB_8			264
#define	GPIOB_9			265
#define	GPIOB_10		266
#define	GPIOB_11		267
#define	GPIOB_12		268
#define	GPIOB_13		269

/* 288-319*/
#define	GPIOP_0			288
#define	GPIOP_1			289
#define	GPIOP_2			290
#define	GPIOP_3			291
#define	GPIOP_4			292
#define	GPIOP_5			293
#define	GPIOP_6			294
#define	GPIOP_7			295
#define	GPIOP_8			296
#define	GPIOP_9			297
#define	GPIOP_10		298
#define	GPIOP_11		299
#define	GPIOP_12		300
#define	GPIOP_13		301

/* 320*/
#define GPIOF_0			320
#define GPIOF_1			321
#define GPIOF_2			322
#define GPIOF_3			323
#define GPIOF_4			324
#define GPIOF_5			325
#define GPIOF_6			326

/* 352*/
#define GPIOAO_0		352
#define GPIOAO_1		353
#define GPIOAO_2		354
#define GPIOAO_3		355
#define GPIOAO_4		356
#define GPIOAO_5		357
#define GPIOAO_6		358
#define GPIOAO_7		359
#define GPIOAO_8		360
#define GPIOAO_9		361
#define GPIOAO_10		362
#define GPIOAO_11		363
#define GPIOAO_12		364
#define GPIOAO_13		365
#define GPIOAO_14		366
#define GPIOAO_15		367
#define GPIOAO_16		368
#define GPIOAO_17		369
#define GPIOAO_18		370
#define GPIOAO_19		371
#define GPIOAO_20		372
#define GPIOAO_21		373
#define GPIOAO_22		374
#define GPIOAO_23		375

/* 384*/
#define GPIOAO_24		384
#define GPIOAO_25		385

/* 416*/
#define	GPIO_TEST_N		416

#ifdef __cplusplus
}
#endif
#endif /* _MESON_C5_GPIO_H_ */
