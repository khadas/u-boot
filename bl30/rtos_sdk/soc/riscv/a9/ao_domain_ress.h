/*
 * Copyright (c) 2021-2023 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __AO_DOMAIN_RES_H__
#define __AO_DOMAIN_RES_H__

#define RTC_MAX_ID	2
//#define RTC_CLK_SRC_USE_24M

#define SUSPEND	0
#define RESUME	1

int ao_domain_suspend(int flag);
inline int post_aodomain_suspend(int flag);
inline int pre_aodomain_resume(int flag);
int ao_domain_resume(int flag);
inline void aoclk_to_24m(void);
inline void aoclk_to_32k(void);
inline void aoclk_switch_32k_to_24m(void);
extern int __lpm_flag;
#define ao_domain_in_lpm_mode()	__lpm_flag
#define pre_aoclk_to_24m()	(aoclk_switch_32k_to_24m())

#define AO_CLK_SYS_SPISG_2		BIT(31)
#define AO_CLK_SYS_SPISG_1		BIT(30)
#define AO_CLK_SYS_SRAM			BIT(29)
#define AO_CLK_SYS_AOCPU		BIT(28)
#define AO_CLK_SYS_CEC			BIT(27)
#define AO_CLK_SYS_RTC_SECURE		BIT(26)
#define AO_CLK_SYS_SPISG_0		BIT(25)
#define AO_CLK_SYS_UART_E		BIT(24)
#define AO_CLK_SYS_UART_D		BIT(23)
#define AO_CLK_SYS_UART_C		BIT(22)
#define AO_CLK_SYS_UART_B		BIT(21)
#define AO_CLK_SYS_IR_CTRL		BIT(20)
#define AO_CLK_SYS_SED			BIT(19)
#define AO_CLK_SYS_I2C_M_D		BIT(18)
#define AO_CLK_SYS_I2C_M_C		BIT(17)
#define AO_CLK_SYS_I2C_M_B		BIT(16)
#define AO_CLK_SYS_I2C_M_A		BIT(15)
#define AO_CLK_SYS_PWM_G		BIT(14)
#define AO_CLK_SYS_PWM_F		BIT(13)
#define AO_CLK_SYS_PWM_E		BIT(12)
#define AO_CLK_SYS_PWM_D		BIT(11)
#define AO_CLK_SYS_PWM_C		BIT(10)
#define AO_CLK_SYS_PWM_B		BIT(9)
#define AO_CLK_SYS_PWM_A		BIT(8)
#define AO_CLK_SYS_PWRCTRL		BIT(7)
#define AO_CLK_SYS_IRQ			BIT(6)
#define AO_CLK_SYS_RTC_DIG		BIT(5)
#define AO_SYS_CLK_PAD			BIT(4)
#define AO_CLK_SYS_RST_CTRL		BIT(3)
#define AO_CLK_SYS_CLKTREE		BIT(2)
#define AO_CLK_SYS_RTC_REG		BIT(1)
#define AO_CLK_SYS_I3C			BIT(0)

#define AO_CLK_ALWAYS_ON()	(~0U)
//#define AO_CLK_ALWAYS_ON()	(AO_CLK_SYS_RTC_REG
//				| AO_CLK_SYS_CLKTREE| AO_CLK_SYS_RST_CTRL
//				| AO_SYS_CLK_PAD| AO_CLK_SYS_RTC_DIG
//				| AO_CLK_SYS_IRQ| AO_CLK_SYS_PWRCTRL
//				|AO_CLK_SYS_AOCPU| AO_CLK_SYS_SRAM)

#endif
