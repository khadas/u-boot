/*
 * Copyright (c) 2021-2023 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __SUSPEND_DEBUG_A9_H__
#define __SUSPEND_DEBUG_A9_H__

#if BL30_SUSPEND_DEBUG_EN
extern struct xPwmMesonVoltage vddcpu_table[];
extern struct xPwmMesonVoltage vddgpu_ddr_HW0ee_table[];
extern struct xPwmMesonVoltage vddnpu_HW1ee_table[];

static void get_board_id(uint32_t *hw_id)
{
	uint32_t hw_id_reg, hw_id_mask = 0xff00, hw_id_shift = 0x8;

	hw_id_reg = REG32(SYSCTRL_SEC_STATUS_REG4);
	*hw_id = (hw_id_reg & hw_id_mask) >> hw_id_shift;
	printf("hw_id: %u\n", *hw_id);
}

static inline void find_vol_by_pwm(u32 duty_reg, enum pwm_voltage_id pwm_id,
	struct xPwmMesonVoltage *vdd_table, char *pwm_name, char *vol_name)
{
	u32 duty_data, vol = 0, table_size;

	duty_data = REG32(duty_reg);
	table_size = vPwmMesonGetVoltTableSize(pwm_id);
	for (u32 i = 0; i < table_size; i++)
		/* coverity[overrun-local : FALSE] */
		if (duty_data == vdd_table[i].Duty_reg) {
			/* coverity[overrun-local : FALSE] */
			vol = vdd_table[i].Voltage_mv;
			break;
		}
	printf("%s 0x%x, %s %d mV\n", pwm_name, duty_data, vol_name, vol);
}

static inline void show_pwm_regs(uint32_t hw_id)
{
	if (!IS_EN(BL30_SHOW_PWM_VOLT))
		return;

	printf("GPIOAO_DS 0x%x\n", REG32(PADCTRL_GPIOAO_DS));
	printf("PIN_MUX_REGD0~1 0x%x 0x%x\n",
		REG32(PADCTRL_PIN_MUX_REGAO_0), REG32(PADCTRL_PIN_MUX_REGAO_1));
	printf("PWM_CLK_A~F 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n",
		REG32(AO_CLKCTRL_PWM_CLK_A_CTRL), REG32(AO_CLKCTRL_PWM_CLK_B_CTRL),
		REG32(AO_CLKCTRL_PWM_CLK_C_CTRL), REG32(AO_CLKCTRL_PWM_CLK_D_CTRL),
		REG32(AO_CLKCTRL_PWM_CLK_E_CTRL), REG32(AO_CLKCTRL_PWM_CLK_F_CTRL));
	printf("PWM_REG_A~F 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\n",
		REG32(AO_PWM_MISC_REG_A), REG32(AO_PWM_MISC_REG_B), REG32(AO_PWM_MISC_REG_C),
		REG32(AO_PWM_MISC_REG_D), REG32(AO_PWM_MISC_REG_E), REG32(AO_PWM_MISC_REG_F));
	printf("hw_id reg: 0x%x\n", REG32(SYSCTRL_SEC_STATUS_REG4));

	if (xGpioGetValue(GPIO_TEST_N) != GPIO_LEVEL_LOW)
		if (hw_id == 0 || hw_id == 10 || hw_id == 11)
			// by401 HW v0 and by408 hw v10 by409 hw v11
			find_vol_by_pwm(AO_PWM_PWM_E,
					VDDEE_DDR_GPU_VOLT,
					vddgpu_ddr_HW0ee_table, "PWM_E", "EE_DDR_GPU");
		else	//by401 HW v1 or v2...
			find_vol_by_pwm(AO_PWM_PWM_F,
					VDD_NPU_EE_VOLT_HW1,
					vddnpu_HW1ee_table, "PWM_F", "EE_NNA");
	else
		printf("EE, DDR GPU(hw0) or NNA(hw1) is poweroff\n");

	if (xGpioGetValue(GPIOD_2) != GPIO_LEVEL_LOW)
		if (hw_id == 0 || hw_id == 10 || hw_id == 11) {
			// by401 HW v0 and by408 hw v10 by409 hw v11
			find_vol_by_pwm(AO_PWM_PWM_A,
					VDDCPU_A78_VOLT, vddcpu_table, "PWM_A", "A78");
			find_vol_by_pwm(AO_PWM_PWM_B,
					VDDCPU_A78_SRAM_VOLT, vddcpu_table, "PWM_B", "A78_SRAM");
			find_vol_by_pwm(AO_PWM_PWM_C,
					VDDCPU_A55_SRAM_VOLT, vddcpu_table, "PWM_C", "A55_SRAM");
			find_vol_by_pwm(AO_PWM_PWM_D,
					VDDCPU_A55_VOLT, vddcpu_table, "PWM_D", "A55");
			find_vol_by_pwm(AO_PWM_PWM_F,
					VDD_NPU_VOLT, vddnpu_HW1ee_table, "PWM_F", "NNA");
		} else {//by401 HW v1 or v2...
			find_vol_by_pwm(AO_PWM_PWM_A,
					VDDCPU_A78_VOLT_HW1, vddcpu_table, "PWM_A", "A78");
			find_vol_by_pwm(AO_PWM_PWM_D,
					VDDCPU_A55_VOLT_HW1, vddcpu_table, "PWM_D", "A55");
			find_vol_by_pwm(AO_PWM_PWM_E,
					VDD_GPU_VOLT_HW1, vddgpu_ddr_HW0ee_table, "PWM_E", "GPU");
			find_vol_by_pwm(AO_PWM_PWM_B,
					VDD_DDR_VOLT_HW1, vddgpu_ddr_HW0ee_table, "PWM_B", "DDR");
		}
	else
		printf("a78 a55, hw0:npu or hw1:gpu ddr is poweroff\n");

}
static const char * const cpu_str[] = {
	[0] = "CPU_TOP",
	[1] = "DSPA",
};

static inline void dump_cpuN_fsm_regs(uint32_t i)
{
	printf("%s_FSM\n", cpu_str[i]);
	for (int j = 0; j < 0x30; j++)
		printf("0x%x\n ", REG32(0x30*i + PWRCTRL_CPUTOP_AUTO_OFF_CTRL0 + 4 * j));
}

static inline void dump_cpu_fsm_regs(void)
{
	/* for s6, have cpu_top and DSPA*/
	if (IS_EN(BL30_DUMP_CPU_FSM)) {
		for (int id = 0; id < 2; id++)
			dump_cpuN_fsm_regs(id);
	}
}
#endif

#endif /* __SUSPEND_DEBUG_A9_H__ */
