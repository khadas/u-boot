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

#define AO_CLK_SYS_PSRAM_AXI	  BIT(31)
#define AO_CLK_SYS_PSRAM_APB	  BIT(30)
#define AO_CLK_SYS_SRAM		   BIT(29)
#define AO_CLK_SYS_AOCPU		  BIT(28)
#define AO_CLK_SYS_ISP			BIT(27)
#define AO_CLK_SYS_RTC_SECURE	 BIT(26)
#define AO_CLK_SYS_AO_SPI		 BIT(25)
#define AO_CLK_SYS_UART_B		 BIT(21)
#define AO_CLK_SYS_UART_A		 BIT(20)
#define AO_CLK_SYS_SED			BIT(19)
#define AO_CLK_SYS_I2C_M_B		BIT(16)
#define AO_CLK_SYS_I2C_M_A		BIT(15)
#define AO_CLK_SYS_IR_CTRL		BIT(12)
#define AO_CLK_SYS_SPISG_0		BIT(11)
#define AO_CLK_SYS_I3C			BIT(10)
#define AO_CLK_SYS_PWM_B		  BIT(9)
#define AO_CLK_SYS_PWM_A		  BIT(8)
#define AO_CLK_SYS_PWRCTRL		BIT(7)
#define AO_CLK_SYS_IRQ			BIT(6)
#define AO_CLK_SYS_RTC_DIG		BIT(5)
#define AO_CLK_SYS_PAD			BIT(4)
#define AO_CLK_SYS_RST_CTRL	   BIT(3)
#define AO_CLK_SYS_CLKTREE		BIT(2)
#define AO_CLK_SYS_RTC_REG		BIT(1)

#define AO_CLK_ALWAYS_ON()	(AO_CLK_SYS_RTC_REG | AO_CLK_SYS_CLKTREE \
	| AO_CLK_SYS_RST_CTRL  | AO_CLK_SYS_RTC_DIG \
	| AO_CLK_SYS_IRQ | AO_CLK_SYS_PWRCTRL | AO_CLK_SYS_AOCPU | AO_CLK_SYS_SRAM)

#define GPIO_CONTROL 1
#ifdef GPIO_CONTROL
#define AO_PADCTRL_BASE			   0xffa04000
#define AO_REG_ADDR(index) (AO_PADCTRL_BASE + ((index) << 2))

// MUX REGAO 0-6: index 0x00 - 0x06
#define AO_MUX_START_IDX 0x00
#define AO_MUX_END_IDX   0x06
#define AO_MUX_COUNT	 (AO_MUX_END_IDX - AO_MUX_START_IDX + 1)

// AO_LOCK_PIN_MUX1: index 0x07
#define AO_LOCK_MUX1_IDX 0x07
// AO_PROT_PIN_MUX1: index 0x08
#define AO_PROT_MUX1_IDX 0x08

// GPIOAO IRQ CTRL: index 0x10 - 0x1c
#define AO_IRQ_START_IDX 0x10
#define AO_IRQ_END_IDX   0x1c
#define AO_IRQ_COUNT	 (AO_IRQ_END_IDX - AO_IRQ_START_IDX + 1)

// AO_LOCK_PIN_MUX0: index 0x1d
#define AO_LOCK_MUX0_IDX 0x1d
// AO_PROT_PIN_MUX0: index 0x1e
#define AO_PROT_MUX0_IDX 0x1e
// AO_PROT_MISC_CTRL0: index 0x1f
#define AO_PROT_MISC_CTRL0_IDX 0x1f

// GPIOAO CTRL: index 0x30 - 0x38
#define AO_GPIO_START_IDX 0x30
#define AO_GPIO_END_IDX   0x38
#define AO_GPIO_COUNT	 (AO_GPIO_END_IDX - AO_GPIO_START_IDX + 1)

// GPIOF CTRL: index 0x28 - 0x2f
#define GPIOF_START_IDX 0x28
#define GPIOF_END_IDX   0x2f
#define GPIOF_COUNT	 (GPIOF_END_IDX - GPIOF_START_IDX + 1)

typedef struct {
	uint32_t ao_mux_regs[AO_MUX_COUNT];
	uint32_t ao_lock_mux1;
	uint32_t ao_prot_mux1;
	uint32_t ao_irq_ctrl[AO_IRQ_COUNT];
	uint32_t ao_lock_mux0;
	uint32_t ao_prot_mux0;
	uint32_t ao_misc_ctrl0;
	uint32_t ao_gpio_ctrl[AO_GPIO_COUNT];
	uint32_t gpiof_ctrl[GPIOF_COUNT];
} padctrl_context_t;
#endif

inline void aoclk_to_24m(void);
inline void aoclk_to_32k(void);
inline void aoclk_to_sysclk(void);
int pso_skip_32k(void);
int ao_domain_suspend(int shutdown_flag);
int ao_domain_resume(int shutdown_flag);
void save_padctrl_registers(void);
void restore_padctrl_registers(void);
extern int __lpm_flag;
#define ao_domain_in_lpm_mode()	__lpm_flag

#endif
