/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#ifndef __AML_LCD_REG_H__
#define __AML_LCD_REG_H__
#include <asm/amlogic/arch/cpu.h>
#include <asm/amlogic/arch/io.h>
#include <asm/amlogic/arch/secure_apb.h>
#include <asm/amlogic/arch/vpu_regs.h>
#include "bl_dummy_regs.h"

struct reg_name_set_s {
	unsigned int reg;
	char *name;
};

#define LCD_REG_DBG_VC_BUS                0
#define LCD_REG_DBG_ANA_BUS               1
#define LCD_REG_DBG_CLK_BUS               2
#define LCD_REG_DBG_PERIPHS_BUS           3
#define LCD_REG_DBG_MIPIHOST_BUS          4
#define LCD_REG_DBG_MIPIPHY_BUS           5
#define LCD_REG_DBG_TCON_BUS              6
#define LCD_REG_DBG_EDPHOST_BUS           7
#define LCD_REG_DBG_EDPDPCD_BUS           8
#define LCD_REG_DBG_COMBOPHY_BUS          9
#define LCD_REG_DBG_RST_BUS               10
#define LCD_REG_DBG_HHI_BUS               11
#define LCD_REG_DBG_MIPIHOST_BUS_SUB_PORT 12
#define LCD_REG_DBG_MIPIPHY_BUS_SUB_PORT  13
#define LCD_REG_DBG_MAX_BUS               0xff


/* ********************************
 * register define
 * ********************************* */
/* base & offset */
#define REG_OFFSET_CBUS(reg)            ((reg) << 2)
#define REG_OFFSET_VCBUS(reg)           ((reg) << 2)
#define REG_OFFSET_DSI_HOST(reg)        ((reg > 0x10000) ? (reg & 0xfff) : ((reg & 0xff) << 2))
#define REG_OFFSET_DSI_PHY(reg)         (reg & 0xfff)
#define REG_OFFSET_TCON_APB(reg)        ((reg) << 2)
#define REG_OFFSET_TCON_APB_BYTE(reg)   (reg)

/* memory mapping */
#define REG_ADDR_AOBUS(reg)             (reg + 0L)
#define REG_ADDR_PERIPHS(reg)           (reg + 0L)
#define REG_ADDR_CBUS(reg)              ((reg > 0x10000) ? (reg + 0L) : \
					(REG_BASE_CBUS + REG_OFFSET_CBUS(reg)))
#define REG_ADDR_RESET(reg)             (reg + 0L)
#define REG_ADDR_HIU(reg)               (reg + 0L)
#define REG_ADDR_COMBO(reg)		(reg + 0L)
#define REG_ADDR_VCBUS(reg)             ((reg > 0x10000) ? (reg + 0L) : \
				(REG_BASE_VCBUS + REG_OFFSET_VCBUS(reg)))

// #define REG_ADDR_DSI_HOST(reg)          (MIPI_DSI_BASE + REG_OFFSET_DSI_HOST(reg))
// #define REG_ADDR_DSI_PHY(reg)           (MIPI_DSI_PHY_BASE + REG_OFFSET_DSI_PHY(reg))
// #define REG_ADDR_DSI_B_HOST(reg)        (MIPI_DSI_B_BASE + REG_OFFSET_DSI_HOST(reg))
// #define REG_ADDR_DSI_B_PHY(reg)         (MIPI_DSI_B_PHY_BASE + REG_OFFSET_DSI_PHY(reg))

#define REG_ADDR_TCON_APB(reg)          (REG_TCON_APB_BASE + REG_OFFSET_TCON_APB(reg))
#define REG_ADDR_TCON_APB_BYTE(reg)     (REG_TCON_APB_BASE + REG_OFFSET_TCON_APB_BYTE(reg))

/*#define HHI_VIID_CLK_DIV     	0x4a*/
#define DAC0_CLK_SEL           28
#define DAC1_CLK_SEL           24
#define DAC2_CLK_SEL           20
#define VCLK2_XD_RST           17
#define VCLK2_XD_EN            16
#define ENCL_CLK_SEL           12
#define VCLK2_XD                0

/*#define HHI_VIID_CLK_CNTL    	0x4b*/
#define VCLK2_EN               19
#define VCLK2_CLK_IN_SEL       16
#define VCLK2_SOFT_RST         15
#define VCLK2_DIV12_EN          4
#define VCLK2_DIV6_EN           3
#define VCLK2_DIV4_EN           2
#define VCLK2_DIV2_EN           1
#define VCLK2_DIV1_EN           0

/*#define HHI_VIID_DIVIDER_CNTL  0x4c*/
#define DIV_CLK_IN_EN          16
#define DIV_CLK_SEL            15
#define DIV_POST_TCNT          12
#define DIV_LVDS_CLK_EN        11
#define DIV_LVDS_DIV2          10
#define DIV_POST_SEL            8
#define DIV_POST_SOFT_RST       7
#define DIV_PRE_SEL             4
#define DIV_PRE_SOFT_RST        3
#define DIV_POST_RST            1
#define DIV_PRE_RST             0

/*#define HHI_VID_CLK_DIV        0x59*/
#define ENCI_CLK_SEL           28
#define ENCP_CLK_SEL           24
#define ENCT_CLK_SEL           20
#define VCLK_XD_RST            17
#define VCLK_XD_EN             16
#define ENCL_CLK_SEL           12
#define VCLK_XD1                8
#define VCLK_XD0                0

/*#define HHI_VID_CLK_CNTL2        0x65*/
#define HDMI_TX_PIXEL_GATE_VCLK  5
#define VDAC_GATE_VCLK           4
#define ENCL_GATE_VCLK           3
#define ENCP_GATE_VCLK           2
#define ENCT_GATE_VCLK           1
#define ENCI_GATE_VCLK           0

//#define LCD_REG_DEBUG		1

/* ********************************
 * register access api
 * ********************************* */
/* use offset address */
static inline unsigned int lcd_combo_dphy_read(unsigned int reg)
{
	unsigned int val;

	val = *(volatile unsigned int *)(REG_ADDR_COMBO(reg));
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);

	return val;
};

static inline void lcd_combo_dphy_write(unsigned int reg, unsigned int val)
{
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);
	*(volatile unsigned int *)REG_ADDR_COMBO(reg) = (val);
};

static inline void lcd_combo_dphy_setb(unsigned int reg, unsigned int val,
				   unsigned int start, unsigned int len)
{
	lcd_combo_dphy_write(reg, ((lcd_combo_dphy_read(reg) &
			~(((1L << (len))-1) << (start))) |
			(((val)&((1L<<(len))-1)) << (start))));
}

static inline unsigned int lcd_combo_dphy_getb(unsigned int reg,
					   unsigned int start,
					   unsigned int len)
{
	return (lcd_combo_dphy_read(reg) >> (start)) & ((1L << (len)) - 1);
}

static inline void lcd_combo_dphy_set_mask(unsigned int reg, unsigned int _mask)
{
	lcd_combo_dphy_write(reg, (lcd_combo_dphy_read(reg) | (_mask)));
}

static inline void lcd_combo_dphy_clr_mask(unsigned int reg, unsigned int _mask)
{
	lcd_combo_dphy_write(reg, (lcd_combo_dphy_read(reg) & (~(_mask))));
}

static inline unsigned int lcd_clk_read(unsigned int reg)
{
	unsigned int val;

	val = *(volatile unsigned int *)(REG_ADDR_HIU(reg));
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);

	return val;
};

static inline void lcd_clk_write(unsigned int reg, unsigned int val)
{
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);
	*(volatile unsigned int *)REG_ADDR_HIU(reg) = (val);
};

static inline void lcd_clk_setb(unsigned int reg, unsigned int val,
		unsigned int start, unsigned int len)
{
	lcd_clk_write(reg, ((lcd_clk_read(reg) &
			~(((1L << (len))-1) << (start))) |
			(((val)&((1L<<(len))-1)) << (start))));
}

static inline unsigned int lcd_clk_getb(unsigned int reg,
		unsigned int start, unsigned int len)
{
	return (lcd_clk_read(reg) >> (start)) & ((1L << (len)) - 1);
}

static inline void lcd_clk_set_mask(unsigned int reg, unsigned int _mask)
{
	lcd_clk_write(reg, (lcd_clk_read(reg) | (_mask)));
}

static inline void lcd_clk_clr_mask(unsigned int reg, unsigned int _mask)
{
	lcd_clk_write(reg, (lcd_clk_read(reg) & (~(_mask))));
}

static inline unsigned int lcd_ana_read(unsigned int reg)
{
	unsigned int val;

	val = *(volatile unsigned int *)(REG_ADDR_HIU(reg));
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);

	return val;
};

static inline void lcd_ana_write(unsigned int reg, unsigned int val)
{
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);
	*(volatile unsigned int *)REG_ADDR_HIU(reg) = (val);
};

static inline void lcd_ana_setb(unsigned int reg, unsigned int val,
		unsigned int start, unsigned int len)
{
	lcd_ana_write(reg, ((lcd_ana_read(reg) &
			~(((1L << (len))-1) << (start))) |
			(((val)&((1L<<(len))-1)) << (start))));
}

static inline unsigned int lcd_ana_getb(unsigned int reg,
		unsigned int start, unsigned int len)
{
	return (lcd_ana_read(reg) >> (start)) & ((1L << (len)) - 1);
}

static inline void lcd_ana_set_mask(unsigned int reg, unsigned int _mask)
{
	lcd_ana_write(reg, (lcd_ana_read(reg) | (_mask)));
}

static inline void lcd_ana_clr_mask(unsigned int reg, unsigned int _mask)
{
	lcd_ana_write(reg, (lcd_ana_read(reg) & (~(_mask))));
}

static inline unsigned int lcd_hiu_read(unsigned int reg)
{
	unsigned int val;

	val = *(volatile unsigned int *)(REG_ADDR_HIU(reg));
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);

	return val;
};

static inline void lcd_hiu_write(unsigned int reg, unsigned int val)
{
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);
	*(volatile unsigned int *)REG_ADDR_HIU(reg) = (val);
};

static inline void lcd_hiu_setb(unsigned int reg, unsigned int val,
				unsigned int start, unsigned int len)
{
	lcd_hiu_write(reg, ((lcd_hiu_read(reg) &
			~(((1L << (len)) - 1) << (start))) |
			(((val) & ((1L << (len)) - 1)) << (start))));
}

static inline unsigned int lcd_hiu_getb(unsigned int reg,
					unsigned int start, unsigned int len)
{
	return (lcd_hiu_read(reg) >> (start)) & ((1L << (len)) - 1);
}

static inline unsigned int lcd_cbus_read(unsigned int reg)
{
	unsigned int val;

	val = (*(volatile unsigned int *)REG_ADDR_CBUS(reg));
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);

	return val;
};

static inline void lcd_cbus_write(unsigned int reg, unsigned int val)
{
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);
	*(volatile unsigned int *)REG_ADDR_CBUS(reg) = (val);
};

static inline void lcd_cbus_setb(unsigned int reg, unsigned int val,
		unsigned int start, unsigned int len)
{
	lcd_cbus_write(reg, ((lcd_cbus_read(reg) &
			~(((1L << (len))-1) << (start))) |
			(((val)&((1L<<(len))-1)) << (start))));
}

static inline unsigned int lcd_cbus_getb(unsigned int reg,
		unsigned int start, unsigned int len)
{
	return (lcd_cbus_read(reg) >> (start)) & ((1L << (len)) - 1);
}

static inline void lcd_cbus_set_mask(unsigned int reg, unsigned int _mask)
{
	lcd_cbus_write(reg, (lcd_cbus_read(reg) | (_mask)));
}

static inline void lcd_cbus_clr_mask(unsigned int reg, unsigned int _mask)
{
	lcd_cbus_write(reg, (lcd_cbus_read(reg) & (~(_mask))));
}

static inline unsigned int lcd_reset_read(unsigned int reg)
{
	unsigned int val;

	val = (*(volatile unsigned int *)REG_ADDR_RESET(reg));
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);

	return val;
};

static inline void lcd_reset_write(unsigned int reg, unsigned int val)
{
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);
	*(volatile unsigned int *)REG_ADDR_RESET(reg) = (val);
};

static inline void lcd_reset_setb(unsigned int reg, unsigned int val,
		unsigned int start, unsigned int len)
{
	lcd_reset_write(reg, ((lcd_reset_read(reg) &
			~(((1L << (len))-1) << (start))) |
			(((val)&((1L<<(len))-1)) << (start))));
}

static inline unsigned int lcd_vcbus_read(unsigned int reg)
{
	unsigned int val;

	val = (*(volatile unsigned int *)REG_ADDR_VCBUS(reg));
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);

	return val;
}

static inline void lcd_vcbus_write(unsigned int reg, unsigned int val)
{
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);
	(*(volatile unsigned int *)REG_ADDR_VCBUS(reg)) = (val);
}

static inline void lcd_vcbus_setb(unsigned int reg, unsigned int val,
		unsigned int start, unsigned int len)
{
	lcd_vcbus_write(reg, ((lcd_vcbus_read(reg) &
			~(((1L << (len))-1) << (start))) |
			(((val)&((1L<<(len))-1)) << (start))));
}

static inline unsigned int lcd_vcbus_getb(unsigned int reg,
		unsigned int start, unsigned int len)
{
	return (lcd_vcbus_read(reg) >> (start)) & ((1L << (len)) - 1);
}

static inline void lcd_vcbus_set_mask(unsigned int reg, unsigned int _mask)
{
	lcd_vcbus_write(reg, (lcd_vcbus_read(reg) | (_mask)));
}

static inline void lcd_vcbus_clr_mask(unsigned int reg, unsigned int _mask)
{
	lcd_vcbus_write(reg, (lcd_vcbus_read(reg) & (~(_mask))));
}

static inline unsigned int lcd_aobus_read(unsigned int reg)
{
	unsigned int val;

	val = (*(volatile unsigned int *)REG_ADDR_AOBUS(reg));
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);

	return val;
};

static inline void lcd_aobus_write(unsigned int reg, unsigned int val)
{
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);
	*(volatile unsigned int *)REG_ADDR_AOBUS(reg) = (val);
};

static inline void lcd_aobus_setb(unsigned int reg, unsigned int val,
		unsigned int start, unsigned int len)
{
	lcd_aobus_write(reg, ((lcd_aobus_read(reg) &
			~(((1L << (len))-1) << (start))) |
			(((val)&((1L<<(len))-1)) << (start))));
}

static inline unsigned int lcd_aobus_getb(unsigned int reg,
		unsigned int start, unsigned int len)
{
	return (lcd_aobus_read(reg) & (((1L << (len)) - 1) << (start)));
}

static inline unsigned int lcd_periphs_read(unsigned int reg)
{
	unsigned int val;

	val = (*(volatile unsigned int *)REG_ADDR_PERIPHS(reg));
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);

	return val;
};

static inline void lcd_periphs_write(unsigned int reg, unsigned int val)
{
	if (bl_debug_print_flag & BL_DBG_PR_REG)
		printf("%s: [0x%08x]=0x%08x\n", __func__, reg, val);
	*(volatile unsigned int *)REG_ADDR_PERIPHS(reg) = (val);
};

static inline void lcd_periphs_setb(unsigned int reg, unsigned int val,
		unsigned int start, unsigned int len)
{
	lcd_periphs_write(reg, ((lcd_periphs_read(reg) &
			~(((1L << (len))-1) << (start))) |
			(((val)&((1L<<(len))-1)) << (start))));
}

static inline unsigned int lcd_periphs_getb(unsigned int reg,
		unsigned int start, unsigned int len)
{
	return (lcd_periphs_read(reg) & (((1L << (len)) - 1) << (start)));
}

static inline void lcd_pinmux_set_mask(unsigned int n, unsigned int _mask)
{
	unsigned int reg = PERIPHS_PIN_MUX_0;

	reg += (n << 2);
	lcd_periphs_write(reg, (lcd_periphs_read(reg) | (_mask)));
}

#endif
