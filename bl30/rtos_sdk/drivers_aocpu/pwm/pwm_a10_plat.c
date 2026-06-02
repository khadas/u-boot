/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * pwm s6 plat driver
 */
#include "FreeRTOS.h"
#include <stdio.h>
#include <common.h>
#include <pwm.h>

struct xPwmMesonChip meson_pwm_chip[] = {
	{ PWM_A, AO_PWM_PWM_A, 0, AO_CLKCTRL_PWM_CLK_A_CTRL, pdTRUE, pdTRUE },
	{ PWM_B, AO_PWM_PWM_B, 0, AO_CLKCTRL_PWM_CLK_B_CTRL, pdTRUE, pdTRUE },
	{ PWM_C, AO_PWM_PWM_C, 0, AO_CLKCTRL_PWM_CLK_C_CTRL, pdTRUE, pdTRUE },
	{ PWM_D, AO_PWM_PWM_D, 0, AO_CLKCTRL_PWM_CLK_D_CTRL, pdTRUE, pdTRUE },
	{ PWM_E, AO_PWM_PWM_E, 0, AO_CLKCTRL_PWM_CLK_E_CTRL, pdTRUE, pdTRUE },
	{ PWM_F, AO_PWM_PWM_F, 0, AO_CLKCTRL_PWM_CLK_F_CTRL, pdTRUE, pdTRUE },
	{ PWM_G, AO_PWM_PWM_G, 0, AO_CLKCTRL_PWM_CLK_G_CTRL, pdTRUE, pdTRUE },
	{ PWM_K, PWM_PWM_K, 0, CLKCTRL_PWM_CLK_K_CTRL, pdTRUE, pdTRUE },
};

/* VDDEE voltage table  volt must ascending */
struct xPwmMesonVoltage vddee_table[] = {
	{ 680, 0xf0000 },  { 690, 0xd0000 },  { 700, 0xc0001 },  { 710, 0xb0002 },
	{ 720, 0xa0003 },  { 730, 0x90004 },  { 740, 0x80005 },  { 750, 0x70006 },
	{ 760, 0x60007 },  { 770, 0x50008 },  { 780, 0x40009 },  { 790, 0x3000a },
	{ 800, 0x2000b },  { 810, 0x1000c },  { 820, 0x0000d },  { 830, 0x0000f },
};

/* VDDEE voltage table  volt must ascending */
struct xPwmMesonVoltage vdd_ddr_table[] = {
	{ 680, 0xf0000 },  { 690, 0xd0000 },  { 700, 0xc0001 },  { 710, 0xb0002 },
	{ 720, 0xa0003 },  { 730, 0x90004 },  { 740, 0x80005 },  { 750, 0x70006 },
	{ 760, 0x60007 },  { 770, 0x50008 },  { 780, 0x40009 },  { 790, 0x3000a },
	{ 800, 0x2000b },  { 810, 0x1000c },  { 820, 0x0000d },  { 830, 0x0000f },
};

/* VDDCPU voltage table  volt must ascending */
// board 2 : vddcpu max 2.4G
struct xPwmMesonVoltage vddcpu_table_board_2[] = {
	{ 670, 0x00240000 },  { 680, 0x00220000 },  { 690, 0x00210001 },  { 700, 0x00200002 },
	{ 710, 0x001f0003 },  { 720, 0x001e0004 },  { 730, 0x001d0005 },  { 740, 0x001c0006 },
	{ 750, 0x001b0007 },  { 760, 0x001a0008 },  { 770, 0x00190009 },  { 780, 0x0018000a },
	{ 790, 0x0017000b },  { 800, 0x0016000c },  { 810, 0x0015000d },  { 820, 0x0014000e },
	{ 830, 0x0013000f },  { 840, 0x00120010 },  { 850, 0x00110011 },  { 860, 0x00100012 },
	{ 870, 0x000f0013 },  { 880, 0x000e0014 },  { 890, 0x000d0015 },  { 900, 0x000c0016 },
	{ 910, 0x000b0017 },  { 920, 0x000a0018 },  { 930, 0x00090019 },  { 940, 0x0008001a },
	{ 950, 0x0007001b },  { 960, 0x0006001c },  { 970, 0x0005001d },  { 980, 0x0004001e },
	{ 990, 0x0003001f },  {1000, 0x00020020 },  {1010, 0x00010021 },  {1020, 0x00000022 },
	{1030, 0x00000024 },
};
// board 0 & 1 : vddcpu max 2G
struct xPwmMesonVoltage vddcpu_table[] = {
	{ 680, 0x1e00000 },  { 690, 0x1c00000 },  { 700, 0x1b00001 },  { 710, 0x1a00002 },
	{ 720, 0x1900003 },  { 730, 0x1800004 },  { 740, 0x1700005 },  { 750, 0x1600006 },
	{ 760, 0x1500007 },  { 770, 0x1400008 },  { 780, 0x1300009 },  { 790, 0x120000a },
	{ 800, 0x110000b },  { 810, 0x100000c },  { 820, 0x00f000d },  { 830, 0x00e000e },
	{ 840, 0x00d000f },  { 850, 0x00c0010 },  { 860, 0x00b0011 },  { 870, 0x00a0012 },
	{ 880, 0x0090013 },  { 890, 0x0080014 },  { 900, 0x0070015 },  { 910, 0x0060016 },
	{ 920, 0x0050017 },  { 930, 0x0040018 },  { 940, 0x0030019 },  { 950, 0x002001a },
	{ 960, 0x001001b },  { 970, 0x000001c },  { 980, 0x000001e },
};

/*
 * todo: need processing here vddee pwmh vddcpu pwmj
 * Different boards may use different pwm channels
 */
pwmchip_t prvMesonVoltToPwmchip(enum pwm_voltage_id voltage_id)
{
	switch (voltage_id) {
	case VDDEE_VOLT:
		return PWM_D;

	case VDDCPU_VOLT:
	case VDDCPU_VOLT2:
		return PWM_F;

	case VDDDDR_VOLT:
		return PWM_A;
	default:
		break;
	}
	return PWM_MUX;
}

/*
 * todo: need processing here
 * Different boards may use different pwm channels
 */
uint32_t prvMesonVoltToPwmchannel(enum pwm_voltage_id voltage_id)
{
	(void)voltage_id;

	return MESON_PWM_0;
}

struct xPwmMesonVoltage *vPwmMesonGetVoltTable(uint32_t voltage_id)
{
	switch (voltage_id) {
	case VDDEE_VOLT:
		return vddee_table;

	case VDDCPU_VOLT:
		return vddcpu_table;

	case VDDCPU_VOLT2:
		return vddcpu_table_board_2;

	case VDDDDR_VOLT:
		return vdd_ddr_table;

	default:
		break;
	}
	return NULL;
}

uint32_t vPwmMesonGetVoltTableSize(uint32_t voltage_id)
{
	switch (voltage_id) {
	case VDDEE_VOLT:
		return sizeof(vddee_table) / sizeof(struct xPwmMesonVoltage);

	case VDDCPU_VOLT:
		return sizeof(vddcpu_table) / sizeof(struct xPwmMesonVoltage);

	case VDDCPU_VOLT2:
		return sizeof(vddcpu_table_board_2) / sizeof(struct xPwmMesonVoltage);

	case VDDDDR_VOLT:
		return sizeof(vdd_ddr_table) / sizeof(struct xPwmMesonVoltage);

	default:
		break;
	}
	return 0;
}

struct xPwmMesonChip *prvIdToPwmChip(uint32_t chip_id)
{
	if (chip_id >= (sizeof(meson_pwm_chip)/sizeof(struct xPwmMesonChip))) {
		printf("pwm chip id is invail!\n");
		return NULL;
	}

	return meson_pwm_chip + chip_id;
}
