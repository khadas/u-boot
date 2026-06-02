/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * platform related header file
 */

#ifndef _MESON_PWM_PLAT_H_
#define _MESON_PWM_PLAT_H_

#ifdef __cplusplus
extern "C" {
#endif
#include <register.h>

enum meson_pwm_id {
	MESON_PWM_A = 0,
	MESON_PWM_B,
	MESON_PWM_C,
	MESON_PWM_D,
	MESON_PWM_E,
	MESON_PWM_F,
	MESON_PWM_G,
	MESON_PWM_H,
	MESON_PWM_I,
	MESON_PWM_J,
	MESON_PWM_K,
	MESON_PWM_L,
	MESON_PWM_M,
	MESON_PWM_N,
	MESON_PWM_INVALID,
};

#define PwmMesonVolt_Duty 1

/* There are x pwm controllers in a9 */
enum pwm_chip_id {
	PWM_A = 0,
	PWM_B,
	PWM_C,
	PWM_D,
	PWM_E,
	PWM_F,
	PWM_G,
	PWM_H,
	PWM_I,
	PWM_J,
	PWM_K,
	PWM_L,
	PWM_M,
	PWM_N,
	PWM_MUX,
};
typedef enum pwm_chip_id pwmchip_t;


/* VDDEE VDDCPU in a9 */
enum pwm_voltage_id {
	VDDCPU_A78_VOLT = 0,
	VDDCPU_A78_SRAM_VOLT,
	VDDCPU_A55_SRAM_VOLT,
	VDDCPU_A55_VOLT,
	VDDEE_DDR_GPU_VOLT,
	VDD_NPU_VOLT,
	//a9 HW1
	VDDCPU_A78_VOLT_HW1,
	VDDCPU_A55_VOLT_HW1,
	VDD_NPU_EE_VOLT_HW1,
	VDD_GPU_VOLT_HW1,
	VDD_DDR_VOLT_HW1,
};

struct xPwmMesonVoltage {
	uint32_t Voltage_mv;
	uint32_t Duty_reg;
};

pwmchip_t prvMesonVoltToPwmchip(enum pwm_voltage_id voltage_id);
uint32_t prvMesonVoltToPwmchannel(enum pwm_voltage_id voltage_id);
struct xPwmMesonVoltage *vPwmMesonGetVoltTable(uint32_t voltage_id);
uint32_t vPwmMesonGetVoltTableSize(uint32_t voltage_id);
struct xPwmMesonChip *prvIdToPwmChip(uint32_t chip_id);

#ifdef __cplusplus
}
#endif
#endif /* _MESON_PWM_PLAT_H_ */
