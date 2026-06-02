/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "FreeRTOS.h"
#include <register.h>
#include <common.h>
#include <gpio.h>
#include "projdefs.h"
#include "gpio_drv.h"
#include "gpio_irq.h"
#include "portmacro.h"

/* gpio irq controller EE */
#define IRQ_GPIO0_NUM 54
#define IRQ_GPIO1_NUM 55
#define IRQ_GPIO2_NUM 56
#define IRQ_GPIO3_NUM 57
#define IRQ_GPIO4_NUM 58
#define IRQ_GPIO5_NUM 59
#define IRQ_GPIO6_NUM 60
#define IRQ_GPIO7_NUM 61
#define IRQ_GPIO8_NUM 62
#define IRQ_GPIO9_NUM 63
#define IRQ_GPIO10_NUM 64
#define IRQ_GPIO11_NUM 65

/* gpio irq controller AO */
#define IRQ_AO_GPIO0_NUM 0
#define IRQ_AO_GPIO1_NUM 1
#define IRQ_AO_GPIO2_NUM 2
#define IRQ_AO_GPIO3_NUM 3
#define IRQ_AO_GPIO4_NUM 4
#define IRQ_AO_GPIO5_NUM 5
#define IRQ_AO_GPIO6_NUM 6
#define IRQ_AO_GPIO7_NUM 7
#define IRQ_AO_GPIO8_NUM 8
#define IRQ_AO_GPIO9_NUM 9
#define IRQ_AO_GPIO10_NUM 10
#define IRQ_AO_GPIO11_NUM 11
#define IRQ_AO_GPIO12_NUM 12
#define IRQ_AO_GPIO13_NUM 13
#define IRQ_AO_GPIO14_NUM 14
#define IRQ_AO_GPIO15_NUM 15
#define IRQ_AO_GPIO16_NUM 16
#define IRQ_AO_GPIO17_NUM 17
#define IRQ_AO_GPIO18_NUM 18
#define IRQ_AO_GPIO19_NUM 19

#define AO_IRQ_NUM_BASE 256	/* Just to discriminate between AO & EE GPIO */

#define REG_PIN_SC2_SEL 0x04
#define REG_EDGE_POL_EXTR 0x1c
#define REG_EDGE_POL_MASK_SC2(x)                                        \
	({                                                              \
		typeof(x) _x = (x);                                     \
		BIT(_x) | BIT(12 + (_x));                               \
	})
#define GPIO_IRQ_FILTER_SHIFT(x) (((x) % 2 == 0) ? 8 : 24)
#define GPIO_IRQ_POL_SHIFT(x) (BIT(0 + (x)))
#define GPIO_IRQ_EDGE_SHIFT(x) (BIT(12 + (x)))
#define GPIO_IRQ_BOTH_SHIFT(x) (BIT(0 + (x)))

static const struct GpioDomain aoDomain = {
	.name = "AO",
	.rPullen = PADCTRL_GPIOAO_I,
	.rPull = PADCTRL_GPIOAO_I,
	.rGpio = PADCTRL_GPIOAO_I,
	.rMux = PADCTRL_PIN_MUX_REGAO_0,
	.rDrv = PADCTRL_GPIOAO_I,
};

static const struct GpioDomain eeDomain = {
	.name = "EE",
	.rPullen = PADCTRL_GPIOZ_I,
	.rPull = PADCTRL_GPIOZ_I,
	.rGpio = PADCTRL_GPIOZ_I,
	.rMux = PADCTRL_PIN_MUX_REG0,
	.rDrv = PADCTRL_GPIOZ_I,
};

static const struct GpioBank gpioBanks[BANK_NUM_MAX] = {
	/* name   pin_num   domain   pullen   pull   dir   out   in   mux   drv  */
	BANK_V2("B",  14, &eeDomain, 0x063,  0, 0x064,  0, 0x062,  0, 0x061,  0, 0x060,  0,
		0x000,  0, 0x067,  0),
	BANK_V2("X",  18, &eeDomain, 0x013,  0, 0x014,  0, 0x012,  0, 0x011,  0, 0x010,  0,
		0x003,  0, 0x017,  0),
	BANK_V2("A",  20, &eeDomain, 0x073,  0, 0x074,  0, 0x072,  0, 0x071,  0, 0x070,  0,
		0x010,  0, 0x077,  0),
	BANK_V2("Z",  16, &eeDomain, 0x003,  0, 0x004,  0, 0x002,  0, 0x001,  0, 0x000,  0,
		0x006,  0, 0x007,  0),
	BANK_V2("H",  8,  &eeDomain, 0x023,  0, 0x024,  0, 0x022,  0, 0x021,  0, 0x020,  0,
		0x00b,  0, 0x027,  0),
	BANK_V2("Y",   8, &eeDomain, 0x083,  0, 0x084,  0, 0x082,  0, 0x081,  0, 0x080,  0,
		0x00c,  0, 0x087,  0),
	BANK_V2("Y1",  2, &eeDomain, 0x083,  8, 0x084,  8, 0x082,  8, 0x081,  8, 0x080,  8,
		0x012, 16, 0x087, 16),
	BANK_V2("M",  8,  &eeDomain, 0x03b,  0, 0x03c,  0, 0x03a,  0, 0x039,  0, 0x038,  0,
		0x008,  0, 0x03f,  0),
	BANK_V2("D",  17, &aoDomain, 0x013,  0, 0x014,  0, 0x012,  0, 0x011,  0, 0x010,  0,
		0x002,  0, 0x017,  0),
	BANK_V2("D1",  1, &aoDomain, 0x013, 17, 0x014, 17, 0x012, 17, 0x011, 17, 0x010, 17,
		0x001, 20, 0x018,  2),
	BANK_V2("AO", 13, &aoDomain, 0x003,  0, 0x004,  0, 0x002,  0, 0x001,  0, 0x000,  0,
		0x000,  0, 0x007,  0),
	BANK_V2("C",  7,  &aoDomain, 0x00b,  0, 0x00c,  0, 0x00a,  0, 0x009,  0, 0x008,  0,
		0x004,  4, 0x00f,  0),
	BANK_V2("TEST_N", 1, &aoDomain, 0x02c, 0, 0x02d, 0, 0x02b, 0, 0x02a,  0, 0x029,  0,
		0x001, 28, 0x030,  0),
};

static struct ParentIRQDesc eeIRQs[] = {
	[GPIO_EE_IRQ_L0]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO0_NUM),
	[GPIO_EE_IRQ_L1]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO1_NUM),
	[GPIO_EE_IRQ_L2]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO2_NUM),
	[GPIO_EE_IRQ_L3]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO3_NUM),
	[GPIO_EE_IRQ_L4]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO4_NUM),
	[GPIO_EE_IRQ_L5]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO5_NUM),
	[GPIO_EE_IRQ_L6]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO6_NUM),
	[GPIO_EE_IRQ_L7]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO7_NUM),
	[GPIO_EE_IRQ_L8]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO8_NUM),
	[GPIO_EE_IRQ_L9]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO9_NUM),
	[GPIO_EE_IRQ_L10] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO10_NUM),
	[GPIO_EE_IRQ_L11] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO11_NUM),
};

static struct ParentIRQDesc aoIRQs[] = {
	[GPIO_AO_IRQ_L0]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO0_NUM),
	[GPIO_AO_IRQ_L1]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO1_NUM),
	[GPIO_AO_IRQ_L2]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO2_NUM),
	[GPIO_AO_IRQ_L3]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO3_NUM),
	[GPIO_AO_IRQ_L4]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO4_NUM),
	[GPIO_AO_IRQ_L5]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO5_NUM),
	[GPIO_AO_IRQ_L6]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO6_NUM),
	[GPIO_AO_IRQ_L7]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO7_NUM),
	[GPIO_AO_IRQ_L8]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO8_NUM),
	[GPIO_AO_IRQ_L9]  = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO9_NUM),
	[GPIO_AO_IRQ_L10] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO10_NUM),
	[GPIO_AO_IRQ_L11] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO11_NUM),
	[GPIO_AO_IRQ_L12] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO12_NUM),
	[GPIO_AO_IRQ_L13] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO13_NUM),
	[GPIO_AO_IRQ_L14] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO14_NUM),
	[GPIO_AO_IRQ_L15] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO15_NUM),
	[GPIO_AO_IRQ_L16] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO16_NUM),
	[GPIO_AO_IRQ_L17] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO17_NUM),
	[GPIO_AO_IRQ_L18] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO18_NUM),
	[GPIO_AO_IRQ_L19] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_AO_GPIO19_NUM),
};

static const struct GpioIRQBank irqBanks[BANK_NUM_MAX] = {
	GPIO_IRQ_BK("B",       0, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("X",      30, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("A",      64, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("Z",      48, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("H",      22, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("Y",      86, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("Y1",     94, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("M",      14, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("D",      AO_IRQ_NUM_BASE + 13, aoIRQs, ARRAY_SIZE(aoIRQs)),
	GPIO_IRQ_BK("D1",     AO_IRQ_NUM_BASE + 30, aoIRQs, ARRAY_SIZE(aoIRQs)),
	GPIO_IRQ_BK("AO",     AO_IRQ_NUM_BASE +  0, aoIRQs, ARRAY_SIZE(aoIRQs)),
	GPIO_IRQ_BK("C",      AO_IRQ_NUM_BASE + 31, aoIRQs, ARRAY_SIZE(aoIRQs)),
	GPIO_IRQ_BK("TEST_N", AO_IRQ_NUM_BASE + 38, aoIRQs, ARRAY_SIZE(aoIRQs)),
};

const struct GpioBank *pGetGpioBank(void)
{
	return gpioBanks;
}

const struct GpioIRQBank *pGetGpioIrqBank(void)
{
	return irqBanks;
}

void prvGpioPlatIrqSetup(uint16_t irqNum, uint8_t line, uint32_t flags)
{
	uint32_t val = 0, val_en = 0;
	uint32_t reg_offset = 0;
	uint16_t bit_offset = 0;
	uint32_t reg_irq_base = 0;
	uint32_t reg_edge_base = 0;

	if (irqNum > AO_IRQ_NUM_BASE) {
		irqNum -= AO_IRQ_NUM_BASE;
		reg_irq_base = GPIO_AO_IRQ_BASE;
		reg_edge_base = 0x2c;
	} else {
		reg_irq_base = GPIO_EE_IRQ_BASE;
		reg_edge_base = REG_EDGE_POL_EXTR;
	}

	bit_offset = ((line % 2) == 0) ? 0 : 16;
	reg_offset = REG_PIN_SC2_SEL + ((line / 2) << 2);

	/* clear both edge */
	REG32_UPDATE_BITS(reg_irq_base + reg_edge_base, GPIO_IRQ_BOTH_SHIFT(line), 0);

	/* set filter */
	REG32_UPDATE_BITS(reg_irq_base + reg_offset, 0x7 << GPIO_IRQ_FILTER_SHIFT(line),
			  0x7 << GPIO_IRQ_FILTER_SHIFT(line));

	/* select trigger pin */
	REG32_UPDATE_BITS(reg_irq_base + reg_offset, 0x7f << bit_offset, irqNum << bit_offset);

	/* set trigger both type */
	if (flags & IRQF_TRIGGER_BOTH) {
		val |= GPIO_IRQ_BOTH_SHIFT(line);
		REG32_UPDATE_BITS(reg_irq_base + reg_edge_base, GPIO_IRQ_BOTH_SHIFT(line), val);
		return;
	}

	/* set trigger single edge or level  type */
	if (flags & (IRQF_TRIGGER_LOW | IRQF_TRIGGER_FALLING))
		val |= GPIO_IRQ_POL_SHIFT(line);

	if (flags & (IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING))
		val_en |= GPIO_IRQ_EDGE_SHIFT(line);

	if (irqNum > AO_IRQ_NUM_BASE) {
		/* gpio_intr_pol */
		REG32_UPDATE_BITS(reg_irq_base, BIT(line), val);
		/* gpio_edge_en */
		REG32_UPDATE_BITS(reg_irq_base + 0x30, BIT(line), val_en);
	} else {
		REG32_UPDATE_BITS(reg_irq_base, REG_EDGE_POL_MASK_SC2(line), val | val_en);
	}
}
