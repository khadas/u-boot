// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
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
#define VDDEE_FF_VALUE                          750
#define VDDEE_TT_VALUE                          780
#define VDDEE_SS_VALUE                          800

/* V1 VDD_DDR PDVFS SS/TT/FF = 0.77V/0.74V/0.72V */
#define VDDDDR_SS_VALUE                             770
#define VDDDDR_TT_VALUE                             740
#define VDDDDR_FF_VALUE                             720
/* DDR vmin_ft set: SS/TT/FF = 0.71V/0.69V/0.65V */
#define VMIN_DDR_SS_VALUE                           710
#define VMIN_DDR_TT_VALUE                           690
#define VMIN_DDR_FF_VALUE                           650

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

bl2_reg_t __bl2_reg[] __attribute__ ((section(".generic_param"))) = {
	//need fine tune
	{ 0, 0, 0xffffffff, 0, 0, 0 },
};

/* gpio/pinmux/pwm init */
/*
 * VDD rail: BY402 IP6232 PMIC board.
 * PWM MMIO voltage/pwm-clock entries are removed; voltage is set
 * over I2C (flag BL2_INIT_STAGE_REG_VDD_INIT). The vmin_ft tables and the
 * pdvfs entries are kept.
 *
 * I2C2 (AO_I2C_C, hw controller 2) GPIOAO_6/7 func 2, slave 0x30,
 * 8bit offset. The bus is brought up by the BL2_INIT_STAGE_REG_BUS_INIT
 * entry below (pinmux via the entry itself + controller init inside
 * BL2) and bound to software bus id 0; rail entries follow
 * (reg = VDD_I2C_REG(sw bus, slave, offset), value = code value):
 *   VDD_CPUL    = BUCK1 VSET 0x54, 0.879V -> sel 0x19  (A55)
 *   VDD_CPUB    = BUCK2 VSET 0x55, 0.959V -> sel 0x20  (A78)
 *   VDD_EE      = BUCK3 VSET 0x56, 0.80V  -> sel 0x13  (BUCK3/4 combined, ctrl 3 only)
 *   VDD_DDR     = BUCK6 VSET 0x59, 0.77V  -> sel 0x11
 * sel = (mV - 562.5) / 12.5, 6bit mask 0x3f.
 *
 * NOTE: bus id / slave address / buck mapping / voltages must match
 * the actual BY402 PMIC wiring; adjust before flashing.
 *
 * DEBUG: BL2 dumps both IP6232 pages (0x00..0xff low page, then the
 * high page via PAGE_SEL) after the last REG_VDD_INIT entry below
 * and restores the low page; remove the dump hook in bl2 regulator
 * when done.
 */
register_ops_t __bl2_ops_reg[MAX_REG_OPS_ENTRIES]
__attribute__ ((section(".misc_param"))) = {
	/* bring up I2C2 (AO_I2C_C): GPIOAO_6/7 -> func 2. Rely on the
	 * external pull-up of PMIC_I2C_C; do not enable internal
	 * pull-up (it pulls to VDDIO_AO and does not meet the IP6232
	 * I2C input threshold). */
	{ VDD_BUS_CFG(VDD_BUS_TYPE_I2C, 2, 0), PADCTRL_PIN_MUX_REGAO_0, VDD_PIN_CFG_LO2HI(VDD_PIN_CFG(0, 7, 1, 2), VDD_PIN_CFG(0, 6, 1, 2)), 0, BL2_INIT_STAGE_REG_BUS_INIT, 0 },
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_REG_PAGE_SEL), IP6232_PAGE_LOW, 0, 0, BL2_INIT_STAGE_REG_VDD_INIT, 0 },
	/* CPU rails over I2C: IP6232 BUCK1/2 */
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_BUCK_VSET(1)), IP6232_BUCK_SEL(1, VCCK_A_VAL), 0, 0, BL2_INIT_STAGE_REG_VDD_INIT, RAIL_VDD_CPUL },
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_BUCK_VSET(2)), IP6232_BUCK_SEL(2, VCCK_B_VAL), 0, 0, BL2_INIT_STAGE_REG_VDD_INIT, RAIL_VDD_CPUB },

	/* CPU SRAM rails over I2C: IP6232 LDO4 = A55_SRAM, LDO3 = A78_SRAM
	 * (LDO3 pairs with DCDC2, LDO4 pairs with DCDC1)
	 * switch to the high page for the LDO VSET regs (0x12x) */
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_REG_PAGE_SEL), IP6232_PAGE_HIGH, 0, 0, BL2_INIT_STAGE_REG_VDD_INIT, 0 },
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_LDO_VSET(4)), IP6232_LDO_SEL(4, VCCK_A_SRAM_VAL), 0, 0, BL2_INIT_STAGE_REG_VDD_INIT, RAIL_VDD_CPUL_MEM },
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_LDO_VSET(3)), IP6232_LDO_SEL(3, VCCK_B_SRAM_VAL), 0, 0, BL2_INIT_STAGE_REG_VDD_INIT, RAIL_VDD_CPUB_MEM },
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_REG_PAGE_SEL), IP6232_PAGE_LOW, 0, 0, BL2_INIT_STAGE_REG_VDD_INIT, 0 },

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
	/* EE over I2C: IP6232 BUCK3, sw bus 0 (I2C2) slave 0x30 */
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_BUCK_VSET(3)), VDD_VALUE(VDD_TRANSPORT_I2C, IP6232_BUCK_SEL(3, VDDEE_SS_VALUE)), 0, 0, BL2_INIT_STAGE_VDDCORE_CONFIG_1, 0 },
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_BUCK_VSET(3)), VDD_VALUE(VDD_TRANSPORT_I2C, IP6232_BUCK_SEL(3, VDDEE_TT_VALUE)), 0, 0, BL2_INIT_STAGE_VDDCORE_CONFIG_2, 0 },
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_BUCK_VSET(3)), VDD_VALUE(VDD_TRANSPORT_I2C, IP6232_BUCK_SEL(3, VDDEE_FF_VALUE)), 0, 0, BL2_INIT_STAGE_VDDCORE_CONFIG_3, 0 },
	/* DDR over I2C: IP6232 BUCK6 */
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_BUCK_VSET(6)), VDD_VALUE(VDD_TRANSPORT_I2C, IP6232_BUCK_SEL(6, VDDDDR_SS_VALUE)), 0, 0, BL2_INIT_STAGE_VDDDDR_CONFIG_1, 0 },
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_BUCK_VSET(6)), VDD_VALUE(VDD_TRANSPORT_I2C, IP6232_BUCK_SEL(6, VDDDDR_TT_VALUE)), 0, 0, BL2_INIT_STAGE_VDDDDR_CONFIG_2, 0 },
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_BUCK_VSET(6)), VDD_VALUE(VDD_TRANSPORT_I2C, IP6232_BUCK_SEL(6, VDDDDR_FF_VALUE)), 0, 0, BL2_INIT_STAGE_VDDDDR_CONFIG_3, 0 },
#else
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_BUCK_VSET(3)), IP6232_BUCK_SEL(3, VDDEE_VAL), 0, 0, BL2_INIT_STAGE_REG_VDD_INIT, 0 },
	{ VDD_I2C_REG(0, IP6232_I2C_SLAVE, IP6232_BUCK_VSET(6)), IP6232_BUCK_SEL(6, VDDDDR_HW1_VAL), 0, 0, BL2_INIT_STAGE_REG_VDD_INIT, 0 },
#endif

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
