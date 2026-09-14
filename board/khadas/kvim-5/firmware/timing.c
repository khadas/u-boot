// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2026 Khadas Technology Co.,Ltd. All rights reserved.
 */

#include <asm/amlogic/arch/secure_apb.h>
#include <asm/amlogic/arch/timing.h>
#include <asm/amlogic/arch/ddr_define.h>
#include <ddr_timing.c>

/*
 * board clk defines
 * CPU_CLK supports the following frequencies:
 *   - CPU_CLK <= 1G: 24M, 100M, 250M, 333M, 500M, 666M, 1G
 *   - 1G < CPU_CLK <= 2.004G: CPU_CLK can be configured to any integer multiple
 *     of 12M, such as 1008M and 2004M.
 * CPU_A78_CLK: big cluster, 12M step, max 2604M.
 */
#define CPU_CLK                                 2004
#define CPU_A78_CLK                             2400

/* vmin_ft set: SS/TT/FF = 0.73V/0.71V/0.68V */
#define VMIN_FF_VALUE                           680
#define VMIN_TT_VALUE                           710
#define VMIN_SS_VALUE                           730
/* EE/NNA PDVFS table vol: SS/TT/FF = 0.80V/0.78V/0.75V */
#define VDDEE_FF_VALUE                          0x70006
#define VDDEE_TT_VALUE                          0x40009
#define VDDEE_SS_VALUE                          0x2000b

/* V1 EE/NNA PDVFS table vol: SS/TT/FF = 0.80V/0.78V/0.75V */
#define VDDEE_FF_HW1_VALUE                          0xA0008
#define VDDEE_TT_HW1_VALUE                          0x7000B
#define VDDEE_SS_HW1_VALUE                          0x5000D
/* V1 VDD_DDR PDVFS SS/TT/FF = 0.77V/0.74V/0.72V */
#define VDDDDR_SS_VALUE                             0x50008
#define VDDDDR_TT_VALUE                             0x80005
#define VDDDDR_FF_VALUE                             0xa0003
/* DDR vmin_ft set: SS/TT/FF = 0.71V/0.69V/0.65V */
#define VMIN_DDR_SS_VALUE                           710
#define VMIN_DDR_TT_VALUE                           690
#define VMIN_DDR_FF_VALUE                           650

#define NEW_HW1_EE_FLAG                       20
#define NEW_HW1_DDR_FLAG                      15
#define NEW_HW1_FLAG                          0xED

board_clk_set_t __board_clk_setting
__attribute__ ((section(".clk_param"))) = {
	/* clock settings for bl2 */
	.cpu_clk	= CPU_CLK,
	.cpu_big_clk	= CPU_A78_CLK,
#ifdef CONFIG_PXP_DDR
	.pxp = 1,
#else
	.pxp = 0,
#endif
	.low_console_baud = CONFIG_LOW_CONSOLE_BAUD,
};

#define VCCK_A_VAL                                AML_VDD_CPUA_INIT_VOLTAGE
#define VCCK_B_VAL                                AML_VDD_CPUB_INIT_VOLTAGE
#define VCCK_A_SRAM_VAL                          AML_VDD_CPUA_SRAM__INIT_VOLTAGE
#define VCCK_B_SRAM_VAL                          AML_VDD_CPUB_SRAM__INIT_VOLTAGE
#define VDDEE_VAL                               AML_VDDEE_INIT_VOLTAGE
#define VDDDDR_HW1_VAL                               AML_VDDDDR_INIT_VOLTAGE

/* VCCK_A PWM table */
#if (VCCK_A_VAL == 969)
#define VCCK_A_VAL_REG  0x0000001c
#elif (VCCK_A_VAL == 959)
#define VCCK_A_VAL_REG  0x0001001b
#elif (VCCK_A_VAL == 949)
#define VCCK_A_VAL_REG  0x0002001a
#elif (VCCK_A_VAL == 939)
#define VCCK_A_VAL_REG  0x00030019
#elif (VCCK_A_VAL == 929)
#define VCCK_A_VAL_REG  0x00040018
#elif (VCCK_A_VAL == 919)
#define VCCK_A_VAL_REG  0x00050017
#elif (VCCK_A_VAL == 909)
#define VCCK_A_VAL_REG  0x00060016
#elif (VCCK_A_VAL == 899)
#define VCCK_A_VAL_REG  0x00070015
#elif (VCCK_A_VAL == 889)
#define VCCK_A_VAL_REG  0x00080014
#elif (VCCK_A_VAL == 879)
#define VCCK_A_VAL_REG  0x00090013
#elif (VCCK_A_VAL == 869)
#define VCCK_A_VAL_REG  0x000a0012
#elif (VCCK_A_VAL == 859)
#define VCCK_A_VAL_REG  0x000b0011
#elif (VCCK_A_VAL == 849)
#define VCCK_A_VAL_REG  0x000c0010
#elif (VCCK_A_VAL == 839)
#define VCCK_A_VAL_REG  0x000d000f
#elif (VCCK_A_VAL == 829)
#define VCCK_A_VAL_REG  0x000e000e
#elif (VCCK_A_VAL == 819)
#define VCCK_A_VAL_REG  0x000f000d
#elif (VCCK_A_VAL == 809)
#define VCCK_A_VAL_REG  0x0010000c
#elif (VCCK_A_VAL == 799)
#define VCCK_A_VAL_REG  0x0011000b
#elif (VCCK_A_VAL == 789)
#define VCCK_A_VAL_REG  0x0012000a
#elif (VCCK_A_VAL == 779)
#define VCCK_A_VAL_REG  0x00130009
#elif (VCCK_A_VAL == 769)
#define VCCK_A_VAL_REG  0x00140008
#elif (VCCK_A_VAL == 759)
#define VCCK_A_VAL_REG  0x00150007
#elif (VCCK_A_VAL == 749)
#define VCCK_A_VAL_REG  0x00160006
#elif (VCCK_A_VAL == 739)
#define VCCK_A_VAL_REG  0x00170005
#elif (VCCK_A_VAL == 729)
#define VCCK_A_VAL_REG  0x00180004
#elif (VCCK_A_VAL == 719)
#define VCCK_A_VAL_REG  0x00190003
#elif (VCCK_A_VAL == 709)
#define VCCK_A_VAL_REG  0x001a0002
#elif (VCCK_A_VAL == 699)
#define VCCK_A_VAL_REG  0x001b0001
#elif (VCCK_A_VAL == 689)
#define VCCK_A_VAL_REG  0x001c0000
#else
#error "VCCK val out of range\n"
#endif

/* VCCK_B PWM table */
#if (VCCK_B_VAL == 969)
#define VCCK_B_VAL_REG  0x0000001c
#elif (VCCK_B_VAL == 959)
#define VCCK_B_VAL_REG  0x0001001b
#elif (VCCK_B_VAL == 949)
#define VCCK_B_VAL_REG  0x0002001a
#elif (VCCK_B_VAL == 939)
#define VCCK_B_VAL_REG  0x00030019
#elif (VCCK_B_VAL == 929)
#define VCCK_B_VAL_REG  0x00040018
#elif (VCCK_B_VAL == 919)
#define VCCK_B_VAL_REG  0x00050017
#elif (VCCK_B_VAL == 909)
#define VCCK_B_VAL_REG  0x00060016
#elif (VCCK_B_VAL == 899)
#define VCCK_B_VAL_REG  0x00070015
#elif (VCCK_B_VAL == 889)
#define VCCK_B_VAL_REG  0x00080014
#elif (VCCK_B_VAL == 879)
#define VCCK_B_VAL_REG  0x00090013
#elif (VCCK_B_VAL == 869)
#define VCCK_B_VAL_REG  0x000a0012
#elif (VCCK_B_VAL == 859)
#define VCCK_B_VAL_REG  0x000b0011
#elif (VCCK_B_VAL == 849)
#define VCCK_B_VAL_REG  0x000c0010
#elif (VCCK_B_VAL == 839)
#define VCCK_B_VAL_REG  0x000d000f
#elif (VCCK_B_VAL == 829)
#define VCCK_B_VAL_REG  0x000e000e
#elif (VCCK_B_VAL == 819)
#define VCCK_B_VAL_REG  0x000f000d
#elif (VCCK_B_VAL == 809)
#define VCCK_B_VAL_REG  0x0010000c
#elif (VCCK_B_VAL == 799)
#define VCCK_B_VAL_REG  0x0011000b
#elif (VCCK_B_VAL == 789)
#define VCCK_B_VAL_REG  0x0012000a
#elif (VCCK_B_VAL == 779)
#define VCCK_B_VAL_REG  0x00130009
#elif (VCCK_B_VAL == 769)
#define VCCK_B_VAL_REG  0x00140008
#elif (VCCK_B_VAL == 759)
#define VCCK_B_VAL_REG  0x00150007
#elif (VCCK_B_VAL == 749)
#define VCCK_B_VAL_REG  0x00160006
#elif (VCCK_B_VAL == 739)
#define VCCK_B_VAL_REG  0x00170005
#elif (VCCK_B_VAL == 729)
#define VCCK_B_VAL_REG  0x00180004
#elif (VCCK_B_VAL == 719)
#define VCCK_B_VAL_REG  0x00190003
#elif (VCCK_B_VAL == 709)
#define VCCK_B_VAL_REG  0x001a0002
#elif (VCCK_B_VAL == 699)
#define VCCK_B_VAL_REG  0x001b0001
#elif (VCCK_B_VAL == 689)
#define VCCK_B_VAL_REG  0x001c0000
#else
#error "VCCK val out of range\n"
#endif

/* VCCK_A_SRAM PWM table  */
#if (VCCK_A_SRAM_VAL == 969)
#define VCCK_A_SRAM_VAL_REG  0x0000001c
#elif (VCCK_A_SRAM_VAL == 959)
#define VCCK_A_SRAM_VAL_REG  0x0001001b
#elif (VCCK_A_SRAM_VAL == 949)
#define VCCK_A_SRAM_VAL_REG  0x0002001a
#elif (VCCK_A_SRAM_VAL == 939)
#define VCCK_A_SRAM_VAL_REG  0x00030019
#elif (VCCK_A_SRAM_VAL == 929)
#define VCCK_A_SRAM_VAL_REG  0x00040018
#elif (VCCK_A_SRAM_VAL == 919)
#define VCCK_A_SRAM_VAL_REG  0x00050017
#elif (VCCK_A_SRAM_VAL == 909)
#define VCCK_A_SRAM_VAL_REG  0x00060016
#elif (VCCK_A_SRAM_VAL == 899)
#define VCCK_A_SRAM_VAL_REG  0x00070015
#elif (VCCK_A_SRAM_VAL == 889)
#define VCCK_A_SRAM_VAL_REG  0x00080014
#elif (VCCK_A_SRAM_VAL == 879)
#define VCCK_A_SRAM_VAL_REG  0x00090013
#elif (VCCK_A_SRAM_VAL == 869)
#define VCCK_A_SRAM_VAL_REG  0x000a0012
#elif (VCCK_A_SRAM_VAL == 859)
#define VCCK_A_SRAM_VAL_REG  0x000b0011
#elif (VCCK_A_SRAM_VAL == 849)
#define VCCK_A_SRAM_VAL_REG  0x000c0010
#elif (VCCK_A_SRAM_VAL == 839)
#define VCCK_A_SRAM_VAL_REG  0x000d000f
#elif (VCCK_A_SRAM_VAL == 829)
#define VCCK_A_SRAM_VAL_REG  0x000e000e
#elif (VCCK_A_SRAM_VAL == 819)
#define VCCK_A_SRAM_VAL_REG  0x000f000d
#elif (VCCK_A_SRAM_VAL == 809)
#define VCCK_A_SRAM_VAL_REG  0x0010000c
#elif (VCCK_A_SRAM_VAL == 799)
#define VCCK_A_SRAM_VAL_REG  0x0011000b
#elif (VCCK_A_SRAM_VAL == 789)
#define VCCK_A_SRAM_VAL_REG  0x0012000a
#elif (VCCK_A_SRAM_VAL == 779)
#define VCCK_A_SRAM_VAL_REG  0x00130009
#elif (VCCK_A_SRAM_VAL == 769)
#define VCCK_A_SRAM_VAL_REG  0x00140008
#elif (VCCK_A_SRAM_VAL == 759)
#define VCCK_A_SRAM_VAL_REG  0x00150007
#elif (VCCK_A_SRAM_VAL == 749)
#define VCCK_A_SRAM_VAL_REG  0x00160006
#elif (VCCK_A_SRAM_VAL == 739)
#define VCCK_A_SRAM_VAL_REG  0x00170005
#elif (VCCK_A_SRAM_VAL == 729)
#define VCCK_A_SRAM_VAL_REG  0x00180004
#elif (VCCK_A_SRAM_VAL == 719)
#define VCCK_A_SRAM_VAL_REG  0x00190003
#elif (VCCK_A_SRAM_VAL == 709)
#define VCCK_A_SRAM_VAL_REG  0x001a0002
#elif (VCCK_A_SRAM_VAL == 699)
#define VCCK_A_SRAM_VAL_REG  0x001b0001
#elif (VCCK_A_SRAM_VAL == 689)
#define VCCK_A_SRAM_VAL_REG  0x001c0000
#else
#error "VCCK val out of range\n"
#endif

/* VCCK_A_SRAM PWM table */
#if (VCCK_B_SRAM_VAL == 969)
#define VCCK_B_SRAM_VAL_REG  0x0000001c
#elif (VCCK_B_SRAM_VAL == 959)
#define VCCK_B_SRAM_VAL_REG  0x0001001b
#elif (VCCK_B_SRAM_VAL == 949)
#define VCCK_B_SRAM_VAL_REG  0x0002001a
#elif (VCCK_B_SRAM_VAL == 939)
#define VCCK_B_SRAM_VAL_REG  0x00030019
#elif (VCCK_B_SRAM_VAL == 929)
#define VCCK_B_SRAM_VAL_REG  0x00040018
#elif (VCCK_B_SRAM_VAL == 919)
#define VCCK_B_SRAM_VAL_REG  0x00050017
#elif (VCCK_B_SRAM_VAL == 909)
#define VCCK_B_SRAM_VAL_REG  0x00060016
#elif (VCCK_B_SRAM_VAL == 899)
#define VCCK_B_SRAM_VAL_REG  0x00070015
#elif (VCCK_B_SRAM_VAL == 889)
#define VCCK_B_SRAM_VAL_REG  0x00080014
#elif (VCCK_B_SRAM_VAL == 879)
#define VCCK_B_SRAM_VAL_REG  0x00090013
#elif (VCCK_B_SRAM_VAL == 869)
#define VCCK_B_SRAM_VAL_REG  0x000a0012
#elif (VCCK_B_SRAM_VAL == 859)
#define VCCK_B_SRAM_VAL_REG  0x000b0011
#elif (VCCK_B_SRAM_VAL == 849)
#define VCCK_B_SRAM_VAL_REG  0x000c0010
#elif (VCCK_B_SRAM_VAL == 839)
#define VCCK_B_SRAM_VAL_REG  0x000d000f
#elif (VCCK_B_SRAM_VAL == 829)
#define VCCK_B_SRAM_VAL_REG  0x000e000e
#elif (VCCK_B_SRAM_VAL == 819)
#define VCCK_B_SRAM_VAL_REG  0x000f000d
#elif (VCCK_B_SRAM_VAL == 809)
#define VCCK_B_SRAM_VAL_REG  0x0010000c
#elif (VCCK_B_SRAM_VAL == 799)
#define VCCK_B_SRAM_VAL_REG  0x0011000b
#elif (VCCK_B_SRAM_VAL == 789)
#define VCCK_B_SRAM_VAL_REG  0x0012000a
#elif (VCCK_B_SRAM_VAL == 779)
#define VCCK_B_SRAM_VAL_REG  0x00130009
#elif (VCCK_B_SRAM_VAL == 769)
#define VCCK_B_SRAM_VAL_REG  0x00140008
#elif (VCCK_B_SRAM_VAL == 759)
#define VCCK_B_SRAM_VAL_REG  0x00150007
#elif (VCCK_B_SRAM_VAL == 749)
#define VCCK_B_SRAM_VAL_REG  0x00160006
#elif (VCCK_B_SRAM_VAL == 739)
#define VCCK_B_SRAM_VAL_REG  0x00170005
#elif (VCCK_B_SRAM_VAL == 729)
#define VCCK_B_SRAM_VAL_REG  0x00180004
#elif (VCCK_B_SRAM_VAL == 719)
#define VCCK_B_SRAM_VAL_REG  0x00190003
#elif (VCCK_B_SRAM_VAL == 709)
#define VCCK_B_SRAM_VAL_REG  0x001a0002
#elif (VCCK_B_SRAM_VAL == 699)
#define VCCK_B_SRAM_VAL_REG  0x001b0001
#elif (VCCK_B_SRAM_VAL == 689)
#define VCCK_B_SRAM_VAL_REG  0x001c0000
#else
#error "VCCK val out of range\n"
#endif

/* VDDEE_VAL_REG GPU DDR One-Way Power*/
#if    (VDDEE_VAL == 690)
#define VDDEE_VAL_REG   0xd0000
#elif (VDDEE_VAL == 700)
#define VDDEE_VAL_REG   0xc0001
#elif (VDDEE_VAL == 710)
#define VDDEE_VAL_REG   0xb0002
#elif (VDDEE_VAL == 720)
#define VDDEE_VAL_REG   0xa0003
#elif (VDDEE_VAL == 730)
#define VDDEE_VAL_REG   0x90004
#elif (VDDEE_VAL == 740)
#define VDDEE_VAL_REG   0x80005
#elif (VDDEE_VAL == 750)
#define VDDEE_VAL_REG   0x70006
#elif (VDDEE_VAL == 760)
#define VDDEE_VAL_REG   0x60007
#elif (VDDEE_VAL == 770)
#define VDDEE_VAL_REG   0x50008
#elif (VDDEE_VAL == 780)
#define VDDEE_VAL_REG   0x40009
#elif (VDDEE_VAL == 790)
#define VDDEE_VAL_REG   0x3000a
#elif (VDDEE_VAL == 800)
#define VDDEE_VAL_REG   0x2000b
#elif (VDDEE_VAL == 810)
#define VDDEE_VAL_REG   0x1000c
#elif (VDDEE_VAL == 820)
#define VDDEE_VAL_REG   0x0000d
#else
#error "VDDEE val out of range\n"
#endif

/* VDDEE_VAL_HW1_REG new hw EE & NNA Power*/
#if    (VDDEE_VAL == 670)
#define VDDEE_VAL_HW1_REG   0x120000
#elif (VDDEE_VAL == 680)
#define VDDEE_VAL_HW1_REG   0x110001
#elif (VDDEE_VAL == 690)
#define VDDEE_VAL_HW1_REG   0x100002
#elif (VDDEE_VAL == 700)
#define VDDEE_VAL_HW1_REG   0xF0003
#elif (VDDEE_VAL == 710)
#define VDDEE_VAL_HW1_REG   0xE0004
#elif (VDDEE_VAL == 720)
#define VDDEE_VAL_HW1_REG   0xD0005
#elif (VDDEE_VAL == 730)
#define VDDEE_VAL_HW1_REG   0xC0006
#elif (VDDEE_VAL == 740)
#define VDDEE_VAL_HW1_REG   0xB0007
#elif (VDDEE_VAL == 750)
#define VDDEE_VAL_HW1_REG   0xA0008
#elif (VDDEE_VAL == 760)
#define VDDEE_VAL_HW1_REG   0x90009
#elif (VDDEE_VAL == 770)
#define VDDEE_VAL_HW1_REG   0x8000A
#elif (VDDEE_VAL == 780)
#define VDDEE_VAL_HW1_REG   0x7000B
#elif (VDDEE_VAL == 790)
#define VDDEE_VAL_HW1_REG   0x6000C
#elif (VDDEE_VAL == 800)
#define VDDEE_VAL_HW1_REG   0x5000D
#elif (VDDEE_VAL == 810)
#define VDDEE_VAL_HW1_REG   0x4000E
#elif (VDDEE_VAL == 820)
#define VDDEE_VAL_HW1_REG   0x3000F
#elif (VDDEE_VAL == 830)
#define VDDEE_VAL_HW1_REG   0x20010
#elif (VDDEE_VAL == 840)
#define VDDEE_VAL_HW1_REG   0x10011
#elif (VDDEE_VAL == 850)
#define VDDEE_VAL_HW1_REG   0x00012
#else
#error "VDDEE val out of range\n"
#endif

/* VDDDDR_VAL_REG DDR One-Way Power*/
#if    (VDDDDR_HW1_VAL == 690)
#define VDDDDR_VAL_REG   0xd0000
#elif (VDDDDR_HW1_VAL == 700)
#define VDDDDR_VAL_REG   0xc0001
#elif (VDDDDR_HW1_VAL == 710)
#define VDDDDR_VAL_REG   0xb0002
#elif (VDDDDR_HW1_VAL == 720)
#define VDDDDR_VAL_REG   0xa0003
#elif (VDDDDR_HW1_VAL == 730)
#define VDDDDR_VAL_REG   0x90004
#elif (VDDDDR_HW1_VAL == 740)
#define VDDDDR_VAL_REG   0x80005
#elif (VDDDDR_HW1_VAL == 750)
#define VDDDDR_VAL_REG   0x70006
#elif (VDDDDR_HW1_VAL == 760)
#define VDDDDR_VAL_REG   0x60007
#elif (VDDDDR_HW1_VAL == 770)
#define VDDDDR_VAL_REG   0x50008
#elif (VDDDDR_HW1_VAL == 780)
#define VDDDDR_VAL_REG   0x40009
#elif (VDDDDR_HW1_VAL == 790)
#define VDDDDR_VAL_REG   0x3000a
#elif (VDDDDR_HW1_VAL == 800)
#define VDDDDR_VAL_REG   0x2000b
#elif (VDDDDR_HW1_VAL == 810)
#define VDDDDR_VAL_REG   0x1000c
#elif (VDDDDR_HW1_VAL == 820)
#define VDDDDR_VAL_REG   0x0000d
#else
#error "VDDDDR val out of range\n"
#endif

bl2_reg_t __bl2_reg[] __attribute__ ((section(".generic_param"))) = {
	//need fine tune
	{ 0, 0, 0xffffffff, 0, 0, 0 },
};

/* gpio/pinmux/pwm init */
register_ops_t __bl2_ops_reg[MAX_REG_OPS_ENTRIES]
__attribute__ ((section(".misc_param"))) = {
	/* config EE vmin_ft value */
	{ 0, VMIN_SS_VALUE, 0xffffffff, 0, BL2_INIT_STAGE_VMIN_FLAG_1, 0 },
	{ 0, VMIN_TT_VALUE, 0xffffffff, 0, BL2_INIT_STAGE_VMIN_FLAG_2, 0 },
	{ 0, VMIN_FF_VALUE, 0xffffffff, 0, BL2_INIT_STAGE_VMIN_FLAG_3, 0 },
	/* config DDR vmin_ft value */
	{ 0, VMIN_DDR_SS_VALUE, 0xffffffff, 0, BL2_INIT_STAGE_VMIN_DDR_FLAG_1, 0 },
	{ 0, VMIN_DDR_TT_VALUE, 0xffffffff, 0, BL2_INIT_STAGE_VMIN_DDR_FLAG_2, 0 },
	{ 0, VMIN_DDR_FF_VALUE, 0xffffffff, 0, BL2_INIT_STAGE_VMIN_DDR_FLAG_3, 0 },
	/* config vcck pwm_a - pwm_e*/
#ifdef CONFIG_PDVFS_ENABLE
	{ AO_PWM_PWM_E, VDDEE_SS_VALUE, 0xffffffff, 0, BL2_INIT_STAGE_VDDCORE_CONFIG_1, (uint8_t)(VDDEE_SS_HW1_VALUE &0xff) },
	{ AO_PWM_PWM_E, VDDEE_TT_VALUE, 0xffffffff, 0, BL2_INIT_STAGE_VDDCORE_CONFIG_2, (uint8_t)(VDDEE_TT_HW1_VALUE &0xff) },
	{ AO_PWM_PWM_E, VDDEE_FF_VALUE, 0xffffffff, 0, BL2_INIT_STAGE_VDDCORE_CONFIG_3, (uint8_t)(VDDEE_FF_HW1_VALUE &0xff) },
	/* V1 board_id=1: VDD_DDR PDVFS */
	{ AO_PWM_PWM_B, VDDDDR_SS_VALUE, 0xffffffff, 0, BL2_INIT_STAGE_VDDDDR_CONFIG_1, 0 },
	{ AO_PWM_PWM_B, VDDDDR_TT_VALUE, 0xffffffff, 0, BL2_INIT_STAGE_VDDDDR_CONFIG_2, 0 },
	{ AO_PWM_PWM_B, VDDDDR_FF_VALUE, 0xffffffff, 0, BL2_INIT_STAGE_VDDDDR_CONFIG_3, 0 },
#else
	{ AO_PWM_PWM_E,		   VDDEE_VAL_REG, 0xffffffff, 0, NEW_HW1_EE_FLAG, (uint8_t)(VDDEE_FF_HW1_VALUE &0xff)},
#endif
	{ AO_PWM_PWM_D,		   VCCK_A_VAL_REG,  0xffffffff, 0, 0, 0 },
	{ AO_PWM_PWM_A,		   VCCK_B_VAL_REG,  0xffffffff, 0, 0, 0 },
	{ AO_PWM_PWM_C,		   VCCK_A_SRAM_VAL_REG,  0xffffffff, 0, 0, 0 },
	{ AO_PWM_PWM_B,		   VCCK_B_SRAM_VAL_REG,  0xffffffff, 0, NEW_HW1_DDR_FLAG, (uint8_t)(VDDDDR_VAL_REG & 0xff) },
	/* config vcck pwm_a - pwm_f,pwm_c & pwm_e is off for new HW1*/
	{ AO_PWM_MISC_REG_A,	   (0x1 << 0),	  (0x1 << 0), 0, 0, 0 },
	{ AO_PWM_MISC_REG_B,	   (0x1 << 0),	  (0x1 << 0), 0, 0, 0 },
	{ AO_PWM_MISC_REG_C,	   (0x1 << 0),	  (0x1 << 0), 0, NEW_HW1_FLAG, 0 },
	{ AO_PWM_MISC_REG_D,	   (0x1 << 0),	  (0x1 << 0), 0, 0, 0 },
	{ AO_PWM_MISC_REG_E,	   (0x1 << 0),	  (0x1 << 0), 0, NEW_HW1_FLAG, 0 },
	{ AO_PWM_MISC_REG_F,	   (0x1 << 0),	  (0x1 << 0), 0, 0, 0 },
	/* set pwm a -pwm f clock rate to 24M, enable them ,pwm_c & pwm_e is off for new HW1*/
	{ AO_CLKCTRL_PWM_CLK_A_CTRL, (0x1 << 8), 0xffffffff, 0, 0, 0 },
	{ AO_CLKCTRL_PWM_CLK_B_CTRL, (0x1 << 8), 0xffffffff, 0, 0, 0 },
	{ AO_CLKCTRL_PWM_CLK_C_CTRL, (0x1 << 8), 0xffffffff, 0, NEW_HW1_FLAG, 0 },
	{ AO_CLKCTRL_PWM_CLK_D_CTRL, (0x1 << 8), 0xffffffff, 0, 0, 0 },
	{ AO_CLKCTRL_PWM_CLK_E_CTRL, (0x1 << 8), 0xffffffff, 0, NEW_HW1_FLAG, 0 },
	{ AO_CLKCTRL_PWM_CLK_F_CTRL, (0x1 << 8), 0xffffffff, 0, 0, 0 },
	/* set GPIOAO_0 GPIOAO_4 mux to pwm_a - pwm_f,pwm_c & pwm_e is off for new HW1 */
	{ PADCTRL_PIN_MUX_REGAO_0,         (0x111011 << 0),       (0xffffff << 0), 0, NEW_HW1_FLAG, 0x42 },
	/* set GPIOAO_2 output high */
	{ PADCTRL_PIN_MUX_REGAO_0,         (0x0 << 8),    (0xf << 8), 0, 0, 0 },
	{ PADCTRL_GPIOAO_OEN,      (0x0 << 2),    (0x1 << 2), 0, 0, 0 },
	{ PADCTRL_GPIOAO_O,        (0x1 << 2),    (0x1 << 2), 0, 0, 0 },
#ifdef CONFIG_NOVERBOSE_BUILD
	 { UART_B_WFIFO, 0, 0xffffffff, 0, 1, 0 },
#endif
};

#define DEV_FIP_SIZE 0x300000
#define DDR_FIP_SIZE 0x40000
/* for all the storage parameter */
#ifdef CONFIG_MTD_SPI_NAND
/* for spinand storage parameter */
storage_parameter_t __store_para __attribute__ ((section(".store_param"))) = {
	.common				= {
		.version = 0x01,
		.device_fip_container_size = CONFIG_TPL_SIZE_PER_COPY,
		.device_fip_container_copies = ((CONFIG_NAND_TPL_COPY_NUM) |
						   (CONFIG_BL2_COPY_NUM << 16) |
						   (BOARD_CONFIG_BL2_LAYOUT_TYPE << 24)),
		.ddr_fip_container_size = BOOTLOADER_DDR_FIP_SIZE,
	},
	.nand				= {
		.version = 0x01,
		.bbt_pages = 1, // TODO: BL2E BBT
		.bbt_start_block = 20,
		.discrete_mode = 1,
		.setup_data.spi_nand_page_size = 2048,
		.reserved.spi_nand_planes_per_lun = 1,
		.reserved_area_blk_cnt = MTD_RSV_BLOCK_CNT,
		.page_per_block = 64,
		.use_param_page_list = 0,
	},
};
#else
storage_parameter_t __store_para __attribute__ ((section(".store_param"))) = {
	.common					= {
		.version			= 0x01,
		.device_fip_container_size	= CONFIG_TPL_SIZE_PER_COPY,
		.device_fip_container_copies    = ((CONFIG_NAND_TPL_COPY_NUM) |
						   (CONFIG_BL2_COPY_NUM << 16) |
						   (BOARD_CONFIG_BL2_LAYOUT_TYPE << 24)),
		.ddr_fip_container_size		= BOOTLOADER_DDR_FIP_SIZE,
	},
	.nand					= {
		.version			= 0x01,
		.bbt_pages			= 0x1,
		.bbt_start_block		= 20,
		.discrete_mode			= 1,
		.setup_data.nand_setup_data = (2 << 20) |		    \
						  (0 << 19) |			  \
						  (1 << 17) |			  \
						  (1 << 14) |			  \
						  (0 << 13) |			  \
						  (64 << 6) |			  \
						  (8 << 0),
		.reserved_area_blk_cnt		= MTD_RSV_BLOCK_CNT,
		.page_per_block			= 64,
		.use_param_page_list		= 0,
	},
};
#endif
