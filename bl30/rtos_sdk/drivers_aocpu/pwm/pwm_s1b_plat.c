/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "FreeRTOS.h"
#include <common.h>
#include <pwm.h>

struct xPwmMesonChip meson_pwm_chip[] = {
	{ PWM_AB, PWMAB_PWM_A, 0, CLKCTRL_PWM_CLK_AB_CTRL, pdFALSE, pdFALSE },
	{ PWM_CD, PWMCD_PWM_A, 0, CLKCTRL_PWM_CLK_CD_CTRL, pdFALSE, pdFALSE },
};

/* VDDEE & VDDCPU voltage table  volt must ascending */
struct xPwmMesonVoltage vddee_table[] = {
	{ 690, 0x00240000 },  { 700, 0x00220000 },  { 710, 0x00210001 },  { 720, 0x00200002 },
	{ 730, 0x001f0003 },  { 740, 0x001e0004 },  { 750, 0x001d0005 },  { 760, 0x001c0006 },
	{ 770, 0x001b0007 },  { 780, 0x001a0008 },  { 790, 0x00190009 },  { 800, 0x0018000a },
	{ 810, 0x0017000b },  { 820, 0x0016000c },  { 830, 0x0015000d },  { 840, 0x0014000e },
	{ 850, 0x0013000f },  { 860, 0x00120010 },  { 870, 0x00110011 },  { 880, 0x00100012 },
	{ 890, 0x000f0013 },  { 900, 0x000e0014 },  { 910, 0x000d0015 },  { 920, 0x000c0016 },
	{ 930, 0x000b0017 },  { 940, 0x000a0018 },  { 950, 0x00090019 },  { 960, 0x0008001a },
	{ 970, 0x0007001b },  { 980, 0x0006001c },  { 990, 0x0005001d },  { 1000, 0x0004001e },
	{ 1010, 0x0003001f }, { 1020, 0x00020020 }, { 1030, 0x00010021 }, { 1040, 0x00000022 },
	{ 1050, 0x00000024 },
};

struct board_pwm_cfg_t {
	uint32_t pwm_ctrl;
	uint32_t pwm_chn;
	struct {
		struct xPwmMesonVoltage *table;
		uint32_t table_size;
	};
};

#define VOLTAGE_TABLE_INFO(x) {x, ARRAY_SIZE(x)}

struct board_pwm_cfg_t board_cfg[] = {
	[VDDEE_VOLT] = {PWM_AB, MESON_PWM_0, VOLTAGE_TABLE_INFO(vddee_table)},
	[VDDCPU_VOLT] = {PWM_AB, MESON_PWM_0, VOLTAGE_TABLE_INFO(vddee_table)},
};

/*
 * todo: need processing here vddee pwmh vddcpu pwmj
 * Different boards may use different pwm channels
 */
pwmchip_t prvMesonVoltToPwmchip(enum pwm_voltage_id voltage_id)
{
	if (!(voltage_id < MAX_ITEM_VOLT))
		return PWM_MUX;

	return (pwmchip_t)board_cfg[voltage_id].pwm_ctrl;
}

/*
 * todo: need processing here
 * Different boards may use different pwm channels
 */
uint32_t prvMesonVoltToPwmchannel(enum pwm_voltage_id voltage_id)
{
	if (!(voltage_id < MAX_ITEM_VOLT))
		return MESON_PWM_2;

	return board_cfg[voltage_id].pwm_chn;
}

struct xPwmMesonVoltage *vPwmMesonGetVoltTable(uint32_t voltage_id)
{
	if (!(voltage_id < MAX_ITEM_VOLT))
		return NULL;

	return board_cfg[voltage_id].table;
}

uint32_t vPwmMesonGetVoltTableSize(uint32_t voltage_id)
{
	if (!(voltage_id < MAX_ITEM_VOLT))
		return 0;

	return board_cfg[voltage_id].table_size;
}

struct xPwmMesonChip *prvIdToPwmChip(uint32_t chip_id)
{
	if (chip_id >= PWM_MUX) {
		printf("pwm chip id is invail!\n");
		return NULL;
	}

	return meson_pwm_chip + chip_id;
}
