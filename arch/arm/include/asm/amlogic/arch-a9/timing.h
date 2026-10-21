/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#ifndef __AML_TIMING_H_
#define __AML_TIMING_H_

#include <asm/amlogic/arch/ddr_define.h>
#include <asm/amlogic/arch/types.h>
//#include <asm/arch/mnPmuSramMsgBlock_ddr3.h>
//#include <asm/arch/mnPmuSramMsgBlock_ddr4.h>
//#include <asm/arch/mnPmuSramMsgBlock_ddr4_2d.h>
//#include <asm/arch/mnPmuSramMsgBlock_lpddr3.h>
//#include <asm/arch/mnPmuSramMsgBlock_lpddr4.h>
//#include <asm/arch/mnPmuSramMsgBlock_lpddr4_2d.h>
//#include <asm/amlogic/arch/dev_parameter.h>

#define BL2_INIT_STAGE_0			0
#define BL2_INIT_STAGE_1			1
#define BL2_INIT_STAGE_2			2
#define BL2_INIT_STAGE_3			3
#define BL2_INIT_STAGE_4			4
#define BL2_INIT_STAGE_5			5
#define BL2_INIT_STAGE_6			6
#define BL2_INIT_STAGE_7			7
#define BL2_INIT_STAGE_8			8
#define BL2_INIT_STAGE_9			9
/*bl2 efuse val flag*/
#define BL2_INIT_STAGE_VDDCORE_CONFIG_1		0x84
#define BL2_INIT_STAGE_VDDCORE_CONFIG_2		0x85
#define BL2_INIT_STAGE_VDDCORE_CONFIG_3		0x86
/* board vmin_flag */
#define BL2_INIT_STAGE_VMIN_FLAG_1     0x87
#define BL2_INIT_STAGE_VMIN_FLAG_2     0x88
#define BL2_INIT_STAGE_VMIN_FLAG_3     0x89
/* V1 VDD_DDR PDVFS flag, SS/TT/FF */
#define BL2_INIT_STAGE_VDDDDR_CONFIG_1		0x8a
#define BL2_INIT_STAGE_VDDDDR_CONFIG_2		0x8b
#define BL2_INIT_STAGE_VDDDDR_CONFIG_3		0x8c
/* DDR vmin_ft flag, SS/TT/FF */
#define BL2_INIT_STAGE_VMIN_DDR_FLAG_1		0x8d
#define BL2_INIT_STAGE_VMIN_DDR_FLAG_2		0x8e
#define BL2_INIT_STAGE_VMIN_DDR_FLAG_3		0x8f

/*
 * Unified regulator engine entries. Requires BL2 with the regulator
 * engine; old BL2 skips them safely.
 * See bl2 plat/a9/include/regulator.h for the full field layout.
 *
 * BL2_INIT_STAGE_REG_BUS_INIT (0xa0): bus bring-up entry
 *   reg   = [31:28] bus type, [27:24] hw bus id (controller
 *           instance of that type, e.g. i2c A..S),
 *           [23:20] sw bus id (abstract bus slot 0..3), [19:0] RFU
 *   value = pinmux register base physical address (0 = no pinmux)
 *   mask  = pinmux config #2[31:16] | config #1[15:0]
 *   udelay = pinmux config #3 (16bit), 0 = unused
 * Each 16bit pinmux config:
 *   [15:12] offset (4byte units), [11:8] shift (nibble index),
 *   [7:4] width (nibble count, 0 = unused), [3:0] value (pin func)
 *
 * BL2_INIT_STAGE_REG_VDD_INIT (0xa1): CPU rail voltage entry,
 *   reg   = [31:28] sw bus id, [27:16] slave address,
 *           [15:0] PMIC register offset
 *   value = data[7:0], rsv_0 = rail id
 * The same reg packing applies to non-PWM vmin entries
 * (VDDCORE/VDDDDR CONFIG_x), which keep the transport selector in
 * the high 8bit of value.
 */#define BL2_INIT_STAGE_REG_BUS_INIT		0xa0
#define BL2_INIT_STAGE_REG_VDD_INIT		0xa1
/* legacy name of BL2_INIT_STAGE_REG_VDD_INIT (pre bus-init split) */
#define BL2_INIT_STAGE_VDD_I2C			BL2_INIT_STAGE_REG_VDD_INIT

#define VDD_BUS_TYPE_NONE	0x0
#define VDD_BUS_TYPE_I2C	0x1
#define VDD_BUS_TYPE_SPMI	0x2
#define VDD_BUS_TYPE_I3C	0x3

#define VDD_BUS_CFG(type, hw, sw)				\
	((((type) & 0xf) << 28) | (((hw) & 0xf) << 24) |	\
	 (((sw) & 0xf) << 20))

/* pack one 16bit pinmux config from nibble-granular fields */
#define VDD_PIN_CFG(offset, shift, width, value)		\
	((((offset) & 0xf) << 12) | (((shift) & 0xf) << 8) |	\
	 (((width) & 0xf) << 4) | ((value) & 0xf))

#define VDD_PIN_CFG_LO2HI(cfg2, cfg1)				\
	((((cfg2) & 0xffff) << 16) | ((cfg1) & 0xffff))

enum vdd_rail {
	RAIL_VDD_EE		= 0x01,
	RAIL_VDD_DDR		= 0x02,
	RAIL_VDD_CPUB		= 0x03,
	RAIL_VDD_CPUB_MEM	= 0x04,
	RAIL_VDD_CPUM		= 0x05,
	RAIL_VDD_CPUM_MEM	= 0x06,
	RAIL_VDD_CPUL		= 0x07,
	RAIL_VDD_CPUL_MEM	= 0x08,
};

/*
 * I2C PMIC voltage entry:
 *   reg   = sw bus id<<28 | slave<<16 | offset[15:0]
 *   value = [transport<<24 |] data
 * Page switch (offset > 0xff) is handled inside BL2.
 */
#define VDD_I2C_REG(bus, slave, offset)			\
	((((bus) & 0xf) << 28) | (((slave) & 0xff) << 16) | ((offset) & 0xffff))

/*
 * Transport selector in the high 8bit of the vmin entry value
 * (VDDCORE/VDDDDR CONFIG_x): 0 = plain MMIO write (reg is a PWM
 * register, low 24bit duty, legacy boards), non-zero = bus write
 * (reg is VDD_I2C_REG, low 8bit data).
 */
#define VDD_TRANSPORT_PWM	0x00
#define VDD_TRANSPORT_I2C	0x01
#define VDD_VALUE(transport, data)	\
	((((transport) & 0xff) << 24) | ((data) & 0xffffff))

/*
 * Injoinic IP6232 PMIC (register map mirrors the kernel driver).
 * BUCK1~8/10 VSET: 562.5mV + sel*12.5mV, 6bit (0.5625~1.2V).
 * LDO VSET lives on the high page, use page switch in the CFG entry.
 */
#define IP6232_I2C_SLAVE	0x30
#define IP6232_REG_PAGE_SEL	0xff
#define IP6232_PAGE_LOW		0x00
#define IP6232_PAGE_HIGH	0x0a

/* BUCK VSET register: DCDC1@0x54 ... DCDC12@0x5f */
#define IP6232_BUCK_VSET(buck)	(0x54 + ((buck) - 1))

/* LDO VSET register: high page, per kernel map LDO1@0x121..LDO11@0x12a;
 * LDO8 shares 0x127 with LDO7 (low/high nibble). The BL2 vdd engine
 * auto-switches PAGE_SEL for offsets > 0xff. Setting LDO7/8 rewrites
 * the whole byte and clobbers the other, so leave them at OTP unless
 * the full byte value is known.
 */
#define IP6232_LDO_VSET(ldo)	(0x120 + ((ldo) >= 8 ? (ldo) - 1 : (ldo)))

/*
 * LDO VSET ranges (mirror kernel ip6232.c linear ranges):
 *   LDO1~4 : 550mV + sel*12.5mV, 6bit (0x0~0x24, max 1.0V)
 *   LDO5~6 : 650mV + sel*25mV,   6bit (0x0~0x2e, max 1.8V)
 *   LDO9~11: 1000mV + sel*25mV,  7bit (0x0~0x5c, max 3.3V)
 * base/step in 0.1mV units.
 */
#define IP6232_LDO_BASE(ldo)	(((ldo) <= 4) ? 5500 : \
				 ((ldo) <= 6) ? 6500 : 10000)
#define IP6232_LDO_STEP(ldo)	(((ldo) <= 4) ? 125 : 250)
/* voltage (mV) -> VSET sel, round UP like kernel regulator core
 * (never below the requested voltage) */
#define IP6232_LDO_SEL(ldo, mv)					\
	(((((mv) * 10 - IP6232_LDO_BASE(ldo)) +			\
	   IP6232_LDO_STEP(ldo) - 1) / IP6232_LDO_STEP(ldo)))

/*
 * VSET range differs per buck (see kernel driver):
 *   BUCK1~6,8,10: 562.5mV + sel*12.5mV, 6bit
 *   BUCK7       : 450mV + sel*12.5mV (kernel ip6232_buck_450_1200),
 *                 usable window 0x09~0x3c (0.5625~1.2V)
 *   BUCK9,11    : 650mV   + sel*12.5mV, 7bit (max 2.1V)
 *   BUCK12      : 1500mV  + sel*25mV,   7bit (max 3.3V)
 * base/step are in 0.1mV units.
 */
#define IP6232_BUCK_BASE(buck)	(((buck) == 9 || (buck) == 11) ? 6500 : \
				 ((buck) == 12 ? 15000 : \
				 ((buck) == 7 ? 4500 : 5625)))
#define IP6232_BUCK_STEP(buck)	((buck) == 12 ? 250 : 125)
/* voltage (mV) -> VSET sel, round UP like kernel regulator core
 * (never below the requested voltage) */
#define IP6232_BUCK_SEL(buck, mv)					\
	(((((mv) * 10 - IP6232_BUCK_BASE(buck)) +			\
	   IP6232_BUCK_STEP(buck) - 1) / IP6232_BUCK_STEP(buck)))


typedef struct ddr_mrs_reg {
	unsigned int cfg_ddr_mr[8];
	unsigned int cfg_ddr_mr11;
	unsigned int cfg_ddr_mr12;
	unsigned int cfg_ddr_mr13;
	unsigned int cfg_ddr_mr14;
	unsigned int cfg_ddr_mr16;
	unsigned int cfg_ddr_mr17;
	unsigned int cfg_ddr_mr22;
	unsigned int cfg_ddr_mr24;
} __attribute__((packed)) ddr_mrs_reg_t;

typedef struct ddr_timing {
	unsigned int identifier;
	unsigned int cfg_ddr_mrd;
	unsigned int cfg_ddr_rfcab;
	unsigned int cfg_ddr_rfcpb;
	unsigned int cfg_ddr_rpab;
	unsigned int cfg_ddr_rppb;
	unsigned int cfg_ddr_rtw;
	unsigned int cfg_ddr_rl;
	unsigned int cfg_ddr_wl;
	unsigned int cfg_ddr_ras;
	unsigned int cfg_ddr_rc;
	unsigned int cfg_ddr_rcd;
	unsigned int cfg_ddr_rrds;
	unsigned int cfg_ddr_rrdl;
	unsigned int cfg_ddr_faw;
	unsigned int cfg_ddr_rtp;
	unsigned int cfg_ddr_wr;
	unsigned int cfg_ddr_wtrs;
	unsigned int cfg_ddr_wtrl;
	unsigned int cfg_ddr_ccds;
	unsigned int cfg_ddr_ccdl;
	unsigned int cfg_ddr_exsr;
	unsigned int cfg_ddr_xs;
	unsigned int cfg_ddr_xp;
	unsigned int cfg_ddr_xpdll;
	unsigned int cfg_ddr_zqcs;
	unsigned int cfg_ddr_cksre;
	unsigned int cfg_ddr_cksrx;
	unsigned int cfg_ddr_cke;
	unsigned int cfg_ddr_mod;
	unsigned int cfg_ddr_dqs;
	unsigned int cfg_ddr_rstl;
	unsigned int cfg_ddr_zqlat;
	unsigned int cfg_ddr_mrr;
	unsigned int cfg_ddr_ckesr;
	unsigned int cfg_ddr_dpd;
	unsigned int cfg_ddr_ckeck;
	unsigned int cfg_ddr_refi;
	unsigned int cfg_ddr_sr;
	unsigned int cfg_ddr_ccdmw;
	unsigned int cfg_ddr_escke;
	unsigned int cfg_ddr_refi_ddr3;
	unsigned int cfg_ddr_dfictrldelay;
	unsigned int cfg_ddr_dfiphywrdata;
	unsigned int cfg_ddr_dfiphywrlat;
	unsigned int cfg_ddr_dfiphyrddataen;
	unsigned int cfg_ddr_dfiphyrdlat;
	unsigned int cfg_ddr_dfictrlupdmin;
	unsigned int cfg_ddr_dfictrlupdmax;
	unsigned int cfg_ddr_dfimstrresp;
	unsigned int cfg_ddr_dfirefmski;
	unsigned int cfg_ddr_dfictrlupdi;
	unsigned int cfg_ddr_dfidramclk;
	unsigned int cfg_ddr_dfilpresp;
	unsigned int cfg_ddr_dfiphymstr;
	unsigned int cfg_ddr_rtodt;
	unsigned int cfg_ddr_wlmrd;
	unsigned int cfg_ddr_wlo;
	unsigned int cfg_ddr_al;
	unsigned int cfg_ddr_zqcl;
	unsigned int cfg_ddr_zqcsi;
	unsigned int cfg_ddr_zqreset;
	unsigned int cfg_ddr_tdqsck_min;
	unsigned int cfg_ddr_tdqsck_max;
	//training_delay_set_ps_t       cfg_ddr_training_delay_ps;
	ddr_mrs_reg_t cfg_ddr_mrs_reg_ps[2];
	unsigned int dfi_odt1_config_ps[2];
	//ddr_mrs_reg_t         cfg_ddr_mrs_reg_ps1;
#if 0
	unsigned int cfg_ddr_mr[8];
	unsigned int cfg_ddr_mr11;
	unsigned int cfg_ddr_mr12;
	unsigned int cfg_ddr_mr13;
	unsigned int cfg_ddr_mr14;
	unsigned int cfg_ddr_mr16;
	unsigned int cfg_ddr_mr17;
	unsigned int cfg_ddr_mr22;
	unsigned int cfg_ddr_mr24;
	unsigned int cfg_ddr_reserve[5];
#endif
} __attribute__((packed)) ddr_timing_t;

typedef struct ddr_phy_common_extra_set {
	unsigned short csr_pllctrl3;
	unsigned short csr_pptctlstatic[4];
	unsigned short csr_trainingincdecdtsmen[4];
	unsigned short csr_tsmbyte0[4];
	unsigned short csr_hwtcamode;
	unsigned short csr_hwtlpcsena;
	unsigned short csr_hwtlpcsenb;
	unsigned short csr_acsmctrl13;
	unsigned short csr_acsmctrl23;
	unsigned char csr_soc_vref_dac1_dfe[36];
} __attribute__((packed)) ddr_phy_common_extra_set_t;

typedef struct pll_ctrl {
	/*Enable flag: 0xa1:need set pll in bl2
	 *  0xa2:need set pll in bl2x
	 *  other: no need
	 */
	unsigned char flag;
	/* Delay time for timing sequence in 10us, range [0 .. 255] */
	unsigned char delay_10u;
	/* PLL clock
	 * syspll       [93 .. 6000]
	 * fixpll       [93 .. 6000]
	 * gp0pll       [93 .. 6000]
	 * gp1pll       [93 .. 6000]
	 * hifipll      [375 .. 6000]
	 */
	unsigned short clkset;
	unsigned int pll_para[8];
	unsigned int reserve;
} __attribute__((packed)) pll_ctrl_t;

typedef struct pll_set {
	/*new struct for sc2 */
	pll_ctrl_t sys_pll_ctrl;
	pll_ctrl_t fix_pll_ctrl;
	pll_ctrl_t gp0_pll_ctrl;
	pll_ctrl_t gp1_pll_ctrl;
	pll_ctrl_t hifi_pll_ctrl;
} __attribute__((packed)) pll_set_t;

typedef struct bl2_sec_parameter {
	/*new struct for sc2 */
	uint32_t version;
	uint32_t bl31_region_start;
	uint32_t bl31_region_size;
	uint32_t bl32_region_start;
	uint32_t bl32_region_size;

	uint32_t RFU[27];
} __attribute__((packed)) sec_parameter_t;

#endif //__AML_TIMING_H_
