// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2021 Amlogic, Inc. All rights reserved.
 */

#include <malloc.h>
#include <amlogic/media/vout/lcd/aml_lcd.h>
#include "../lcd_reg.h"
#include "../lcd_common.h"
#include "lcd_clk_config.h"
#include "lcd_clk_ctrl.h"
#include "lcd_clk_utils.h"
#include <amlogic/clk_measure.h>
#include "../connectors/lcd_connector.h"

#ifdef CONFIG_MESON_A9
/*
 *  DSI_VCO(2.8G) --- 3od --- dsi_phy_clk(2div)
 *        |                        '--- host clk
 *        '--- /enc_xd --- encl_clk
 * -----------------------------------------------------
 * SW arch:
 * PLL: 1.4~2.8G VCO, 0 od
 * 3 od + dsi_phy_clk(2div) as special for phy div
 */

static void lcd_set_pll(struct aml_lcd_drv_s *pdrv)
{
	LCDPR("TODO");
}

static void lcd_clk_set_a9(struct aml_lcd_drv_s *pdrv)
{
	lcd_set_pll(pdrv);
}

static void lcd_set_vid_pll_div_a9(struct aml_lcd_drv_s *pdrv)
{
	struct lcd_clk_config_s *cconf;
	unsigned int shift_val, shift_sel;

	if (lcd_debug_print_flag & LCD_DBG_PR_ADV2)
		LCDPR("[%d]: %s\n", pdrv->index, __func__);
	cconf = get_lcd_clk_config(pdrv);
	if (!cconf)
		return;

	if (cconf->data->pll_data[0]->div_sel_max == CLK_DIV_SEL_1 ||
	    cconf->pll_config->div_sel > cconf->data->pll_data[0]->div_sel_max ||
	    cconf->pll_config->div_sel >= ARRAY_SIZE(lcd_clk_div_table)) {
		LCDERR("[%d]: invalid clk divider\n", pdrv->index);
		return;
	}

	shift_val = lcd_clk_div_table[cconf->pll_config->div_sel].shift_val;
	shift_sel = lcd_clk_div_table[cconf->pll_config->div_sel].shift_sel;

	if (shift_val == 0xffff) { /* if divide by 1 */
		lcd_combo_dphy_setb(CLKCTRL_DSI_PLL_CLK_DIV, 1, 18, 1);
	} else {
		lcd_combo_dphy_setb(CLKCTRL_DSI_PLL_CLK_DIV, 0, 18, 1);
		lcd_combo_dphy_setb(CLKCTRL_DSI_PLL_CLK_DIV, shift_sel, 16, 2);
		lcd_combo_dphy_setb(CLKCTRL_DSI_PLL_CLK_DIV, 1, 15, 1);
		lcd_combo_dphy_setb(CLKCTRL_DSI_PLL_CLK_DIV, shift_val, 0, 15);
		lcd_combo_dphy_setb(CLKCTRL_DSI_PLL_CLK_DIV, 0, 15, 1);
	}
	/* Enable the final output clock */
	lcd_combo_dphy_setb(CLKCTRL_DSI_PLL_CLK_DIV, 1, 19, 1);
}

static void lcd_set_vclk_crt(struct aml_lcd_drv_s *pdrv)
{
	struct lcd_clk_config_s *cconf;
	unsigned int reg_vid_clk_div, reg_vid_clk_ctrl;
	unsigned int encl_clk_sel_bit, encl_clk_sel;
	unsigned int encl_gate_bit;


	if (lcd_debug_print_flag & LCD_DBG_PR_ADV2)
		LCDPR("%s\n", __func__);
	cconf = get_lcd_clk_config(pdrv);
	if (!cconf)
		return;
	switch (cconf->pll_config->pll_id) {
	case 1:
		reg_vid_clk_div = CLKCTRL_VIID_CLK_DIV;
		reg_vid_clk_ctrl = CLKCTRL_VIID_CLK_CTRL;
		encl_clk_sel_bit = 8;
		encl_clk_sel = 8;
		encl_gate_bit = 11;
		break;
	case 0:
	default:
		reg_vid_clk_div = CLKCTRL_VID_CLK_DIV;
		reg_vid_clk_ctrl = CLKCTRL_VID_CLK_CTRL;
		encl_clk_sel_bit = 12;
		encl_clk_sel = 0;
		encl_gate_bit = 10;
		break;
	}

	lcd_clk_setb(reg_vid_clk_ctrl, 0, VCLK2_EN, 1);
	udelay(2);

	lcd_set_vid_pll_div_a9(pdrv);

#ifdef CONFIG_AML_LCD_PXP
	/* setup the XD divider value */
	lcd_clk_setb(reg_vid_clk_div, 0, VCLK2_XD, 8);
	udelay(5);
	/* select vid_pll_clk */
	lcd_clk_setb(reg_vid_clk_ctrl, 6, VCLK2_CLK_IN_SEL, 3);
#else
	/* setup the XD divider value */
	lcd_clk_setb(reg_vid_clk_div, (cconf->xd - 1), VCLK2_XD, 8);
	udelay(5);

	/* select dsi_pll_clk */
	lcd_clk_setb(reg_vid_clk_ctrl, cconf->data->vclk_sel, VCLK2_CLK_IN_SEL, 3);
#endif
	/* [15:12] encl_clk_sel, select vclk2_div1 */
	lcd_clk_setb(CLKCTRL_VIID_CLK_DIV, encl_clk_sel, encl_clk_sel_bit, 4);
	/* release vclk2_div_reset and enable vclk2_div */
	lcd_clk_setb(reg_vid_clk_div, 1, VCLK2_XD_EN, 2);
	udelay(5);
	lcd_clk_setb(reg_vid_clk_ctrl, 1, VCLK2_DIV1_EN, 1);
	lcd_clk_setb(reg_vid_clk_ctrl, 1, VCLK2_SOFT_RST, 1);
	lcd_clk_setb(reg_vid_clk_ctrl, 0, VCLK2_SOFT_RST, 1);
	udelay(5);

	/* enable CTS_ENCL clk gate */
	lcd_clk_setb(CLKCTRL_VID_CLK_CTRL2, 1, encl_gate_bit, 1);

	lcd_clk_setb(reg_vid_clk_ctrl, 1, VCLK2_EN, 1);

	if (pdrv->config.basic.lcd_type == LCD_MIPI &&
	    pdrv->config.control.mipi_cfg.multi_port_cfg & BIT(0)) {
		lcd_clk_setb(CLKCTRL_VID_CLK_CTRL2, 3, 16, 1);
		lcd_clk_setb(CLKCTRL_VIID_CLK_DIV, 1, 8, 4); // seltect enc1 clk source
		lcd_clk_setb(CLKCTRL_VID_CLK_CTRL, 1, 1, 1); // enable div2 gate
	}
	udelay(2);
}

static void lcd_clk_disable_a9(struct aml_lcd_drv_s *pdrv)
{
	lcd_clk_setb(CLKCTRL_VIID_CLK_CTRL, 0, VCLK2_EN, 1);
	lcd_clk_setb(CLKCTRL_VID_CLK_CTRL2, 0, ENCL_GATE_VCLK, 1);

	lcd_ana_write(ANACTRL_DSIPLL_CTRL0, 0x0);
	lcd_ana_write(ANACTRL_DSIPLL_CTRL1, 0x0);
	lcd_ana_write(ANACTRL_DSIPLL_CTRL2, 0x0);
	lcd_ana_write(ANACTRL_DSIPLL_CTRL3, 0x0);
}

// ANACTRL_DSIPLL_CTRL3
//  [8]    : dsi_pll_ssc_en
//  [13:10]: dsi_pll_ssc_str_m
//  [19:16]: dsi_pll_ssc_dep_sel
//  [23:22]: dsi_pll_ss_mode
static void lcd_pll_ss_enable(struct aml_lcd_drv_s *pdrv, int status)
{
	LCDPR("TODO\n");
}

static int lcd_prbs_test_a9(struct aml_lcd_drv_s *pdrv, unsigned int ms,
			    unsigned int mode_flag)
{
	LCDPR("TODO\n");
	return 0;
}

static void lcd_clk_reg_dump_a9(struct aml_lcd_drv_s *pdrv)
{
	int i;
	unsigned int *table = NULL, size = 0;
	unsigned int clk_reg_table[][2] = {
		{
			CLKCTRL_VID_CLK_CTRL,
			CLKCTRL_VID_CLK_DIV,
		},
		{
			CLKCTRL_VIID_CLK_CTRL,
			CLKCTRL_VIID_CLK_DIV,
		}
	};
	unsigned int key_clk_msr_id[] = {52, 53};

	table = clk_reg_table[pdrv->index];
	size = ARRAY_SIZE(clk_reg_table[pdrv->index]);
	for (i = 0; i < size; i++)
		printf("clk [0x%08x] = 0x%08x\n", table[i], lcd_clk_read(table[i]));
	printf("clk [0x%08x] = 0x%08x\n",
			CLKCTRL_VID_CLK_CTRL2, lcd_clk_read(CLKCTRL_VID_CLK_CTRL2));


	table = key_clk_msr_id;
	size = ARRAY_SIZE(key_clk_msr_id);
	for (i = 0; i < size; i++)
		clk_msr(table[i]);

}

static struct lcd_pll_data_s lcd_pll_data_a9_0 = {
	.pll_od_fb = 0,
	.pll_m_max = 511,
	.pll_m_min = 2,
	.pll_n_max = 1,
	.pll_n_min = 1,
	.pll_frac_range = (1 << 17),
	.pll_frac_sign_bit = 18,
	.pll_od_sel_max = 5,
	.pll_ref_fmax = 24000000,
	.pll_ref_fmin = 24000000,
	.pll_vco_fmax = 2800000000ULL,
	.pll_vco_fmin = 1400000000ULL,
	.pll_out_fmax = 2800000000ULL,
	.pll_out_fmin = 1400000000ULL,
	.od_cnt = 0,
	.have_tcon_div = 0,
	.div_in_fmax = 2800000000ULL,
	.div_out_fmax = 2800000000,
	.div_sel_max = CLK_DIV_SEL_15,
};

static struct lcd_clk_data_s lcd_clk_data_a9_0 = {
	.pll_data[0] = &lcd_pll_data_a9_0,
	.pll_data[1] = NULL,
	.xd_out_fmax = 2800000000,
	.phy_clk_location = 1,

	.vclk_sel = 3, // dsi_pll_clk
	.enc_clk_msr_id = 53,
	.fifo_clk_msr_id = 71,

	.xd_max = 128,
	.phy_div_max = 128,

	.ss_support = 1,

	.clk_parameter_init = NULL,
	.clk_generate_parameter = lcd_clk_generate_dft,
	.pll_frac_generate = NULL,
	.set_ss = NULL,
	.clk_ss_enable = lcd_pll_ss_enable,
	.pll_frac_set = NULL,
	.clk_set = lcd_clk_set_a9,
	.vclk_crt_set = lcd_set_vclk_crt,
	.clk_disable = lcd_clk_disable_a9,
	.clktree_set = NULL,
	.clk_config_init_print = lcd_clk_config_init_print_dft,
	.clk_config_print = NULL,
	.clk_reg_print = lcd_clk_reg_dump_a9,
	.prbs_test = lcd_prbs_test_a9,
};

static struct lcd_pll_data_s lcd_pll_data_a9_1 = {
	.pll_od_fb = 0,
	.pll_m_max = 511,
	.pll_m_min = 2,
	.pll_n_max = 1,
	.pll_n_min = 1,
	.pll_frac_range = (1 << 17),
	.pll_frac_sign_bit = 18,
	.pll_od_sel_max = 5,
	.pll_ref_fmax = 24000000,
	.pll_ref_fmin = 24000000,
	.pll_vco_fmax = 2800000000ULL,
	.pll_vco_fmin = 1400000000ULL,
	.pll_out_fmax = 2800000000ULL,
	.pll_out_fmin = 1400000000ULL,
	.od_cnt = 0,
	.have_tcon_div = 0,
	.div_in_fmax = 2800000000ULL,
	.div_out_fmax = 2800000000,
	.div_sel_max = CLK_DIV_SEL_15,
};

static struct lcd_clk_data_s lcd_clk_data_a9_1 = {
	.pll_data[0] = &lcd_pll_data_a9_1,
	.pll_data[1] = NULL,
	.xd_out_fmax = 2800000000,
	.phy_clk_location = 1,

	.vclk_sel = 3, // dsi_pll_clk
	.enc_clk_msr_id = 53,
	.fifo_clk_msr_id = 71,

	.xd_max = 128,
	.phy_div_max = 128,

	.ss_support = 1,

	.clk_parameter_init = NULL,
	.clk_generate_parameter = lcd_clk_generate_dft,
	.pll_frac_generate = NULL,
	.set_ss = NULL,
	.clk_ss_enable = lcd_pll_ss_enable,
	.pll_frac_set = NULL,
	.clk_set = lcd_clk_set_a9,
	.vclk_crt_set = lcd_set_vclk_crt,
	.clk_disable = lcd_clk_disable_a9,
	.clktree_set = NULL,
	.clk_config_init_print = lcd_clk_config_init_print_dft,
	.clk_config_print = NULL,
	.clk_reg_print = lcd_clk_reg_dump_a9,
	.prbs_test = lcd_prbs_test_a9,
};

struct lcd_clk_config_s *lcd_clk_config_chip_init_a9(struct aml_lcd_drv_s *pdrv)
{
	struct lcd_clk_config_s *cconf;
	unsigned int size;

	if (!pdrv)
		return NULL;

	if (!pdrv->clk_conf) {
		cconf = (struct lcd_clk_config_s *)malloc(sizeof(struct lcd_clk_config_s));
		if (!cconf) {
			LCDERR("[%d]: %s: Not enough memory\n", pdrv->index, __func__);
			return NULL;
		}
	} else {
		cconf = (struct lcd_clk_config_s *)pdrv->clk_conf;
	}

	memset(cconf, 0, sizeof(struct lcd_clk_config_s));

	cconf->pll_conf_num = 1;
	size = cconf->pll_conf_num * sizeof(struct lcd_pll_config_s);
	cconf->pll_config = (struct lcd_pll_config_s *)malloc(size);
	if (!cconf->pll_config) {
		LCDERR("[%d]: %s: Not enough memory for pll config\n", pdrv->index, __func__);
		free(cconf);
		return NULL;
	}
	memset(cconf->pll_config, 0, size);
	if (pdrv->index == 0) {
		cconf->data = &lcd_clk_data_a9_0;
		cconf->pll_config->pll_id = 0;
		cconf->pll_config->pll_offset = 0;
	} else if (pdrv->index == 1) {
		cconf->data = &lcd_clk_data_a9_1;
		cconf->pll_config->pll_id = 1;
		cconf->pll_config->pll_offset = (0x5 << 2);
	}
	return cconf;
}
#endif
