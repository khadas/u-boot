/*
 * Copyright (c) 2021-2023 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __SUSPEND_DEBUG_S7D_H__
#define __SUSPEND_DEBUG_S7D_H__

#if BL30_SUSPEND_DEBUG_EN
extern struct xPwmMesonVoltage vddee_table[];
extern struct xPwmMesonVoltage vddcpu_table[];

static inline void show_pwm_regs(void)
{
	uint32_t duty_reg, vol = 0, table_size;

	if (IS_EN(BL30_SHOW_PWM_VOLT)) {
		// printf("PIN_MUX_REGD 0x%x\n", REG32(PADCTRL_PIN_MUX_REGD));
		printf("GPIOE_DS 0x%x\n", REG32(PADCTRL_GPIOE_DS));
		printf("PWM_CLK_IJ 0x%x\n", REG32(CLKCTRL_PWM_CLK_IJ_CTRL));
		printf("PWM_CLK_GH 0x%x\n", REG32(CLKCTRL_PWM_CLK_GH_CTRL));
		printf("PWM_REG_J 0x%x\n", REG32(PWM_MISC_REG_J));
		printf("PWM_REG_H 0x%x\n", REG32(PWM_MISC_REG_H));
		duty_reg = REG32(PWM_PWM_H);
		table_size = vPwmMesonGetVoltTableSize(VDDEE_VOLT);
		for (uint32_t i = 0; i < table_size; i++)
			if (duty_reg == vddee_table[i].Duty_reg) {
				vol = vddee_table[i].Voltage_mv;
				break;
			}
		printf("PWM_H 0x%x,vddee %d mV\n", duty_reg, vol);

		if (xGpioGetValue(GPIO_TEST_N) != GPIO_LEVEL_LOW) {
			duty_reg = REG32(PWM_PWM_J);
			table_size = vPwmMesonGetVoltTableSize(VDDCPU_VOLT);
			for (uint32_t i = 0; i < table_size; i++)
				if (duty_reg == vddcpu_table[i].Duty_reg) {
					vol = vddcpu_table[i].Voltage_mv;
					break;
				}
			printf("PWM_J 0x%x, vddcpu %d mV\n", duty_reg, vol);
		} else
			printf("vddcpu is poweroff\n");
	}
}
static const char * const cpu_str[] = {
	[0] = "CPU0",
	[1] = "CPU1",
	[2] = "CPU2",
	[3] = "CPU3",
	[4] = "CPU_TOP",
};

static inline void dump_cpuN_fsm_regs(uint32_t i)
{
	printf("%s_FSM\n", cpu_str[i]);
	for (int j = 0; j < 0x30; j++)
		printf("0x%x\n ", REG32(0x30*i + PWRCTRL_CPU0_AUTO_OFF_CTRL0 + 4 * j));
}

static inline void dump_cpu_fsm_regs(void)
{
	/* for s7d, have core0~3 and cpu_top */
	if (IS_EN(BL30_DUMP_CPU_FSM)) {
		for (int id = 0; id < 5; id++)
			dump_cpuN_fsm_regs(id);
	}
}
#endif

#endif /* __SUSPEND_DEBUG_S7D_H__ */
