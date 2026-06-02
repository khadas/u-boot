/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * pwm a9 plat driver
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
	{ PWM_H, PWM_PWM_H, 0, CLKCTRL_PWM_CLK_H_CTRL, pdTRUE, pdTRUE },
	{ PWM_I, PWM_PWM_I, 0, CLKCTRL_PWM_CLK_I_CTRL, pdTRUE, pdTRUE },
	{ PWM_J, PWM_PWM_J, 0, CLKCTRL_PWM_CLK_J_CTRL, pdTRUE, pdTRUE },
	{ PWM_K, PWM_PWM_K, 0, CLKCTRL_PWM_CLK_K_CTRL, pdTRUE, pdTRUE },
	{ PWM_L, PWM_PWM_L, 0, CLKCTRL_PWM_CLK_L_CTRL, pdTRUE, pdTRUE },
	{ PWM_M, PWM_PWM_M, 0, CLKCTRL_PWM_CLK_M_CTRL, pdTRUE, pdTRUE },
	{ PWM_N, PWM_PWM_N, 0, CLKCTRL_PWM_CLK_N_CTRL, pdTRUE, pdTRUE },
};

/*  voltage table  volt must ascending */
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

struct xPwmMesonVoltage vddgpu_ddr_HW0ee_table[] = {
	{ 680, 0xf0000 },  { 690, 0xd0000 },  { 700, 0xc0001 },  { 710, 0xb0002 },
	{ 720, 0xa0003 },  { 730, 0x90004 },  { 740, 0x80005 },  { 750, 0x70006 },
	{ 760, 0x60007 },  { 770, 0x50008 },  { 780, 0x40009 },  { 790, 0x3000a },
	{ 800, 0x2000b },  { 810, 0x1000c },  { 820, 0x0000d },  { 830, 0x0000f },
};

struct xPwmMesonVoltage vddnpu_HW1ee_table[] = {
	{ 660, 0x140000 }, { 670, 0x120000 }, { 680, 0x110001 }, { 690, 0x100002 },
	{ 700, 0x0f0003 }, { 710, 0x0e0004 }, { 720, 0x0d0005 }, { 730, 0x0c0006 },
	{ 740, 0x0b0007 }, { 750, 0x0a0008 }, { 760, 0x090009 }, { 770, 0x08000a },
	{ 780, 0x07000b }, { 790, 0x06000c }, { 800, 0x05000d }, { 810, 0x04000e },
	{ 820, 0x03000f }, { 830, 0x020010 }, { 840, 0x010011 }, { 850, 0x12 },
	{ 860, 0x14 },
};

pwmchip_t prvMesonVoltToPwmchip(enum pwm_voltage_id voltage_id)
{
	switch (voltage_id) {
	case VDDCPU_A78_VOLT:
	case VDDCPU_A78_VOLT_HW1:
		return PWM_A;

	case VDDCPU_A78_SRAM_VOLT:
	case VDD_DDR_VOLT_HW1:
		return PWM_B;

	case VDDCPU_A55_SRAM_VOLT:
		return PWM_C;

	case VDDCPU_A55_VOLT:
	case VDDCPU_A55_VOLT_HW1:
		return PWM_D;

	case VDDEE_DDR_GPU_VOLT:
	case VDD_GPU_VOLT_HW1:
		return PWM_E;

	case VDD_NPU_VOLT:
	case VDD_NPU_EE_VOLT_HW1:
		return PWM_F;

	default:
		break;
	}
	return PWM_MUX;
}

uint32_t prvMesonVoltToPwmchannel(enum pwm_voltage_id voltage_id)
{
	(void)voltage_id;

	return MESON_PWM_0;
}

struct xPwmMesonVoltage *vPwmMesonGetVoltTable(uint32_t voltage_id)
{
	switch (voltage_id) {
	case VDDCPU_A78_VOLT:
	case VDDCPU_A78_SRAM_VOLT:
	case VDDCPU_A55_SRAM_VOLT:
	case VDDCPU_A55_VOLT:
	case VDDCPU_A78_VOLT_HW1:
	case VDDCPU_A55_VOLT_HW1:
		return vddcpu_table;

	case VDDEE_DDR_GPU_VOLT:
	case VDD_GPU_VOLT_HW1:
	case VDD_DDR_VOLT_HW1:
		return vddgpu_ddr_HW0ee_table;

	case VDD_NPU_VOLT:
	case VDD_NPU_EE_VOLT_HW1:
		return vddnpu_HW1ee_table;

	default:
		break;
	}
	return NULL;
}

uint32_t vPwmMesonGetVoltTableSize(uint32_t voltage_id)
{
	switch (voltage_id) {
	case VDDCPU_A78_VOLT:
	case VDDCPU_A78_SRAM_VOLT:
	case VDDCPU_A55_SRAM_VOLT:
	case VDDCPU_A55_VOLT:
	case VDDCPU_A78_VOLT_HW1:
	case VDDCPU_A55_VOLT_HW1:
		return sizeof(vddcpu_table) / sizeof(struct xPwmMesonVoltage);

	case VDDEE_DDR_GPU_VOLT:
	case VDD_GPU_VOLT_HW1:
	case VDD_DDR_VOLT_HW1:
		return sizeof(vddgpu_ddr_HW0ee_table) / sizeof(struct xPwmMesonVoltage);

	case VDD_NPU_VOLT:
	case VDD_NPU_EE_VOLT_HW1:
		return sizeof(vddnpu_HW1ee_table) / sizeof(struct xPwmMesonVoltage);

	default:
		break;
	}
	return 0;
}

struct xPwmMesonChip *prvIdToPwmChip(uint32_t chip_id)
{
	if (chip_id >= PWM_MUX) {
		printf("pwm chip id is invail!\n");
		return NULL;
	}

	return meson_pwm_chip + chip_id;
}
