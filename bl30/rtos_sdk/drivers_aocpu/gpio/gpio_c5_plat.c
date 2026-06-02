/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * gpio driver platform data
 */
#include "FreeRTOS.h"
#include <register.h>
#include <common.h>
#include <gpio.h>
#include "projdefs.h"
#include "gpio_drv.h"
#include "gpio_irq.h"
#include "portmacro.h"

/* ee gpio irq controller */
#define IRQ_GPIO0_NUM			54
#define IRQ_GPIO1_NUM			55
#define IRQ_GPIO2_NUM			56
#define IRQ_GPIO3_NUM			57
#define IRQ_GPIO4_NUM			58
#define IRQ_GPIO5_NUM			59
#define IRQ_GPIO6_NUM			60
#define IRQ_GPIO7_NUM			61
#define IRQ_GPIO8_NUM			62
#define IRQ_GPIO9_NUM			63
#define IRQ_GPIO10_NUM			64
#define IRQ_GPIO11_NUM			65

#define REG_PIN_SC2_SEL			0x04
#define REG_EDGE_POL_EXTR		0x1c
#define REG_EDGE_POL_MASK_SC2(x)			\
	({typeof(x) _x = (x); BIT(_x) | BIT(12 + (_x)); })
#define GPIO_IRQ_FILTER_SHIFT(x)	(((x) % 2 == 0) ? 8 : 24)
#define GPIO_IRQ_POL_SHIFT(x)		(BIT(0 + (x)))
#define GPIO_IRQ_EDGE_SHIFT(x)		(BIT(12 + (x)))
#define GPIO_IRQ_BOTH_SHIFT(x)		(BIT(0 + (x)))

/* ao gpio irq controller */
#define IRQ_AO_GPIO0_NUM		0
#define IRQ_AO_GPIO1_NUM		1
#define IRQ_AO_GPIO2_NUM		2
#define IRQ_AO_GPIO3_NUM		3
#define IRQ_AO_GPIO4_NUM		4
#define IRQ_AO_GPIO5_NUM		5
#define IRQ_AO_GPIO6_NUM		6
#define IRQ_AO_GPIO7_NUM		7
#define IRQ_AO_GPIO8_NUM		8
#define IRQ_AO_GPIO9_NUM		9
#define IRQ_AO_GPIO10_NUM		10
#define IRQ_AO_GPIO11_NUM		11
#define IRQ_AO_GPIO12_NUM		12
#define IRQ_AO_GPIO13_NUM		13
#define IRQ_AO_GPIO14_NUM		14
#define IRQ_AO_GPIO15_NUM		15
#define IRQ_AO_GPIO16_NUM		16
#define IRQ_AO_GPIO17_NUM		17
#define IRQ_AO_GPIO18_NUM		18
#define IRQ_AO_GPIO19_NUM		19

#define AO_REG_BOTH_EDGE		0x2c
#define AO_REG_EDGE_POL			0x30
#define AO_IRQ_NUM_BASE 256	/* Just to discriminate between AO & EE GPIO */

static const struct GpioDomain eeDomain = {
	.name = "EE",
	.rPullen = PADCTRL_GPIOMCLK_I,
	.rPull = PADCTRL_GPIOMCLK_I,
	.rGpio = PADCTRL_GPIOMCLK_I,
	.rMux = PADCTRL_PIN_MUX_REG0,
	.rDrv = PADCTRL_GPIOMCLK_I,
};

static const struct GpioDomain aoDomain = {
	.name = "AO",
	.rPullen = PADCTRL_GPIOP_I,
	.rPull = PADCTRL_GPIOP_I,
	.rGpio = PADCTRL_GPIOP_I,
	.rMux = PADCTRL_PIN_MUX_REGAO_0,
	.rDrv = PADCTRL_GPIOP_I,
};

static const struct GpioBank gpioBanks[BANK_NUM_MAX] = {
	/*      name   pin num       pullen     pull      dir      out      in      mux   ds*/
	BANK_V2("MCLK", 4,  &eeDomain, 0x03, 0, 0x04, 0, 0x02, 0, 0x01, 0, 0x00, 0, 0x0d,
	     0, 0x07, 0),
	BANK_V2("X",    14, &eeDomain, 0x13, 0, 0x14, 0, 0x12, 0, 0x11, 0, 0x10, 0, 0x03,
	     0, 0x17, 0),
	BANK_V2("ADC",  8,  &eeDomain, 0x23, 0, 0x24, 0, 0x22, 0, 0x21, 0, 0x20, 0, 0x07,
	     0, 0x27, 0),
	BANK_V2("E",    8,  &eeDomain, 0x2b, 0, 0x2c, 0, 0x2a, 0, 0x29, 0, 0x28, 0, 0x08,
	     0, 0x2f, 0),
	BANK_V2("D",   12,  &eeDomain, 0x33, 0, 0x34, 0, 0x32, 0, 0x31, 0, 0x30, 0, 0x0b,
	     0, 0x37, 0),
	BANK_V2("A",   7,   &eeDomain, 0x3b, 0, 0x3c, 0, 0x3a, 0, 0x39, 0, 0x38, 0, 0x05,
	     0, 0x3f, 0),
	BANK_V2("DSI", 10,  &eeDomain, 0x43, 0, 0x44, 0, 0x42, 0, 0x41, 0, 0x40, 0, 0x10,
	     0, 0x47, 0),
	BANK_V2("C",   8,   &eeDomain, 0x53, 0, 0x54, 0, 0x52, 0, 0x51, 0, 0x50, 0, 0x06,
	     0, 0x57, 0),
	BANK_V2("B",   14,  &eeDomain, 0x63, 0, 0x64, 0, 0x62, 0, 0x61, 0, 0x60, 0, 0x00,
	     0, 0x67, 0),
	BANK_V2("P",   14,  &aoDomain, 0x03, 0, 0x04, 0, 0x02, 0, 0x01, 0, 0x00, 0, 0x05,
	     0, 0x07, 0),
	BANK_V2("F",   7,   &aoDomain, 0x0b, 0, 0x0c, 0, 0x0a, 0, 0x09, 0, 0x08, 0, 0x03,
	     0, 0x0f, 0),
	BANK_V2("AO",  24,  &aoDomain, 0x13, 0, 0x14, 0, 0x12, 0, 0x11, 0, 0x10, 0, 0x00,
	     0, 0x17, 0),
	BANK_V2("AO1", 2,   &aoDomain, 0x13, 24, 0x14, 24, 0x12, 24, 0x11, 24, 0x10, 24, 0x04,
	     0, 0x18, 20),
	BANK_V2("TEST_N", 1, &aoDomain, 0x23, 0, 0x24, 0, 0x22, 0, 0x21, 0, 0x20, 0, 0x03,
	     28, 0x27, 0)
};

static struct ParentIRQDesc eeIRQs[] = {
	[GPIO_EE_IRQ_L0] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_GPIO0_NUM),
	[GPIO_EE_IRQ_L1] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_GPIO1_NUM),
	[GPIO_EE_IRQ_L2] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_GPIO2_NUM),
	[GPIO_EE_IRQ_L3] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_GPIO3_NUM),
	[GPIO_EE_IRQ_L4] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_GPIO4_NUM),
	[GPIO_EE_IRQ_L5] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_GPIO5_NUM),
	[GPIO_EE_IRQ_L6] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_GPIO6_NUM),
	[GPIO_EE_IRQ_L7] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_GPIO7_NUM),
	[GPIO_EE_IRQ_L8] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_GPIO8_NUM),
	[GPIO_EE_IRQ_L9] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_GPIO9_NUM),
	[GPIO_EE_IRQ_L10] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO10_NUM),
	[GPIO_EE_IRQ_L11] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID, IRQ_GPIO11_NUM),
};

static struct ParentIRQDesc aoIRQs[] = {
	[GPIO_AO_IRQ_L0] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_AO_GPIO0_NUM),
	[GPIO_AO_IRQ_L1] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_AO_GPIO1_NUM),
	[GPIO_AO_IRQ_L2] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_AO_GPIO2_NUM),
	[GPIO_AO_IRQ_L3] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_AO_GPIO3_NUM),
	[GPIO_AO_IRQ_L4] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_AO_GPIO4_NUM),
	[GPIO_AO_IRQ_L5] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_AO_GPIO5_NUM),
	[GPIO_AO_IRQ_L6] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_AO_GPIO6_NUM),
	[GPIO_AO_IRQ_L7] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_AO_GPIO7_NUM),
	[GPIO_AO_IRQ_L8] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_AO_GPIO8_NUM),
	[GPIO_AO_IRQ_L9] = PARENT_IRQ_BK(NULL, 0, GPIO_INVALID,  IRQ_AO_GPIO9_NUM),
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
	GPIO_IRQ_BK("MCLK",    73, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("X",       42, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("ADC",     77, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("E",       34, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("D",       22, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("A",       56, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("DSI",     63, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("C",       14, eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("B",       0,  eeIRQs, ARRAY_SIZE(eeIRQs)),
	GPIO_IRQ_BK("P",       AO_IRQ_NUM_BASE + 33, aoIRQs, ARRAY_SIZE(aoIRQs)),
	GPIO_IRQ_BK("F",       AO_IRQ_NUM_BASE + 26, aoIRQs, ARRAY_SIZE(aoIRQs)),
	GPIO_IRQ_BK("AO",      AO_IRQ_NUM_BASE + 0,  aoIRQs, ARRAY_SIZE(aoIRQs)),
	GPIO_IRQ_BK("AO1",     AO_IRQ_NUM_BASE + 24, aoIRQs, ARRAY_SIZE(aoIRQs)),
	GPIO_IRQ_BK("TESTN",   AO_IRQ_NUM_BASE + 47, aoIRQs, ARRAY_SIZE(aoIRQs))
};

const struct GpioBank *pGetGpioBank(void)
{
	return gpioBanks;
}

const struct GpioIRQBank *pGetGpioIrqBank(void)
{
	return irqBanks;
}

static void prvGpioEESetupIRQ(uint16_t irqNum, uint8_t line, uint32_t flags)
{
	uint32_t val = 0;
	uint32_t reg_offset = 0;
	uint16_t bit_offset = 0;

	bit_offset = ((line % 2) == 0) ? 0 : 16;
	reg_offset = REG_PIN_SC2_SEL + ((line / 2) << 2);

	/* clear both edge */
	REG32_UPDATE_BITS(GPIO_EE_IRQ_BASE + REG_EDGE_POL_EXTR,
			  GPIO_IRQ_BOTH_SHIFT(line), 0);

	/* set filter */
	REG32_UPDATE_BITS(GPIO_EE_IRQ_BASE + reg_offset,
			  0x7 << GPIO_IRQ_FILTER_SHIFT(line),
			  0x7 << GPIO_IRQ_FILTER_SHIFT(line));

	/* select trigger pin */
	REG32_UPDATE_BITS(GPIO_EE_IRQ_BASE + reg_offset,
			  0x7f << bit_offset, irqNum << bit_offset);

	/* set trigger both type */
	if (flags & IRQF_TRIGGER_BOTH) {
		val |= GPIO_IRQ_BOTH_SHIFT(line);
		REG32_UPDATE_BITS(GPIO_EE_IRQ_BASE + REG_EDGE_POL_EXTR,
				  GPIO_IRQ_BOTH_SHIFT(line), val);
		return;
	}

	/* set trigger single edge or level  type */
	if (flags & (IRQF_TRIGGER_LOW | IRQF_TRIGGER_FALLING))
		val |= GPIO_IRQ_POL_SHIFT(line);

	if (flags & (IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING))
		val |= GPIO_IRQ_EDGE_SHIFT(line);

	REG32_UPDATE_BITS(GPIO_EE_IRQ_BASE, REG_EDGE_POL_MASK_SC2(line), val);
}

static void prvGpioAOSetupIRQ(uint16_t irqNum, uint8_t line, uint32_t flags)
{
	uint32_t val = 0;
	uint32_t reg_offset = 0;
	uint16_t bit_offset = 0;

	bit_offset = ((line % 2) == 0) ? 0 : 16;
	reg_offset = REG_PIN_SC2_SEL + ((line / 2) << 2);

	/* clear both edge */
	REG32_UPDATE_BITS(GPIO_AO_IRQ_BASE + AO_REG_BOTH_EDGE, BIT(line), 0);

	/* set filter */
	REG32_UPDATE_BITS(GPIO_AO_IRQ_BASE + reg_offset,
			  0x7 << GPIO_IRQ_FILTER_SHIFT(line),
			  0x7 << GPIO_IRQ_FILTER_SHIFT(line));

	/* select trigger pin */
	REG32_UPDATE_BITS(GPIO_AO_IRQ_BASE + reg_offset,
			  0x7f << bit_offset, irqNum << bit_offset);

	/* set trigger both type */
	if (flags & IRQF_TRIGGER_BOTH) {
		val |= GPIO_IRQ_BOTH_SHIFT(line);
		REG32_UPDATE_BITS(GPIO_AO_IRQ_BASE + AO_REG_BOTH_EDGE, BIT(line), val);
		return;
	}

	/* set trigger single edge or level  type */
	if (flags & (IRQF_TRIGGER_LOW | IRQF_TRIGGER_FALLING))
		REG32_UPDATE_BITS(GPIO_AO_IRQ_BASE, BIT(line), BIT(line));

	if (flags & (IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING))
		REG32_UPDATE_BITS(GPIO_AO_IRQ_BASE + AO_REG_EDGE_POL, BIT(line), BIT(line));
}

void prvGpioPlatIrqSetup(uint16_t irqNum, uint8_t line, uint32_t flags)
{
	if (irqNum > AO_IRQ_NUM_BASE) {
		irqNum -= AO_IRQ_NUM_BASE;
		prvGpioAOSetupIRQ(irqNum, line, flags);
	} else {
		prvGpioEESetupIRQ(irqNum, line, flags);
	}
}
