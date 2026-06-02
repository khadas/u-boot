/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * platform related header file
 */

#ifndef _MESON_S1B_GPIO_H_
#define _MESON_S1B_GPIO_H_

#ifdef __cplusplus
extern "C" {
#endif
#define GPIO_NUM_MAX		42	/* actual numbers of pins */
#define BANK_NUM_MAX		7	/* numbers of gpio bank */
#define IRQ_REG_NUM		8	/* numbers of irq relative reg */

#define GPIO_INVALID		0xffff

/* GPIO_B */
#define GPIOB_NUM_BASE		(0 << 5)
#define GPIOB_0			(GPIOB_NUM_BASE + 0)
#define GPIOB_1			(GPIOB_NUM_BASE + 1)
#define GPIOB_2			(GPIOB_NUM_BASE + 2)
#define GPIOB_3			(GPIOB_NUM_BASE + 3)
#define GPIOB_4			(GPIOB_NUM_BASE + 4)
#define GPIOB_5			(GPIOB_NUM_BASE + 5)

/* GPIO_D */
#define GPIOD_NUM_BASE		(1 << 5)
#define GPIOD_0			(GPIOD_NUM_BASE + 0)
#define GPIOD_1			(GPIOD_NUM_BASE + 1)
#define GPIOD_2			(GPIOD_NUM_BASE + 2)
#define GPIOD_3			(GPIOD_NUM_BASE + 3)
#define GPIOD_4			(GPIOD_NUM_BASE + 4)
#define GPIOD_5			(GPIOD_NUM_BASE + 5)
#define GPIOD_6			(GPIOD_NUM_BASE + 6)
#define GPIOD_7			(GPIOD_NUM_BASE + 7)
#define GPIOD_8			(GPIOD_NUM_BASE + 8)
#define GPIOD_9			(GPIOD_NUM_BASE + 9)
#define GPIOD_10		(GPIOD_NUM_BASE + 10)
#define GPIOD_11		(GPIOD_NUM_BASE + 11)

/* GPIO_H */
#define GPIOH_NUM_BASE		(2 << 5)
#define GPIOH_0			(GPIOH_NUM_BASE + 0)
#define GPIOH_1			(GPIOH_NUM_BASE + 1)
#define GPIOH_2			(GPIOH_NUM_BASE + 2)
#define GPIOH_3			(GPIOH_NUM_BASE + 3)
#define GPIOH_4			(GPIOH_NUM_BASE + 4)
#define GPIOH_5			(GPIOH_NUM_BASE + 5)
#define GPIOH_6			(GPIOH_NUM_BASE + 6)
#define GPIOH_7			(GPIOH_NUM_BASE + 7)
#define GPIOH_8			(GPIOH_NUM_BASE + 8)
#define GPIOH_9			(GPIOH_NUM_BASE + 9)
#define GPIOH_10		(GPIOH_NUM_BASE + 10)

/* GPIOZ */
#define GPIOZ_NUM_BASE		(3 << 5)
#define GPIOZ_0			(GPIOZ_NUM_BASE + 0)
#define GPIOZ_1			(GPIOZ_NUM_BASE + 1)
#define GPIOZ_2			(GPIOZ_NUM_BASE + 2)
#define GPIOZ_3			(GPIOZ_NUM_BASE + 3)
#define GPIOZ_4			(GPIOZ_NUM_BASE + 4)
#define GPIOZ_5			(GPIOZ_NUM_BASE + 5)

/* GPIOZ1 */
#define GPIOZ1_NUM_BASE		(4 << 5)
#define GPIOZ_6			(GPIOZ1_NUM_BASE + 0)
#define GPIOZ_7			(GPIOZ1_NUM_BASE + 1)

/* GPIO_C */
#define GPIOC_NUM_BASE		(5 << 5)
#define GPIOC_0			(GPIOC_NUM_BASE + 0)
#define GPIOC_1			(GPIOC_NUM_BASE + 1)
#define GPIOC_2			(GPIOC_NUM_BASE + 2)
#define GPIOC_3			(GPIOC_NUM_BASE + 3)

/* TEST_N */
#define GPIO_TEST_NUM_BASE	(6 << 5)
#define GPIO_TEST_N		(GPIO_TEST_NUM_BASE + 0)

#ifdef __cplusplus
}
#endif
#endif
