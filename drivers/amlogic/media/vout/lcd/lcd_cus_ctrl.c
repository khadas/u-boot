// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <malloc.h>
#include <amlogic/media/vout/lcd/lcd_cus_ctrl.h>
#include "lcd_common.h"

#define UFR_TMG_PARSE        "cus_ctrl ufr_tmg"
#define DFR_TMG_PARSE        "cus_ctrl dfr_tmg"
#define EXT_TMG_PARSE        "cus_ctrl ext_tmg"
#define TUNING_ATTR_PARSE    "cus_ctrl tuning_attr"
#define CLK_ADV_PARSE        "cus_ctrl clk_adv"

static int lcd_cus_ctrl_parse_clk_adv_dts(struct aml_lcd_drv_s *pdrv,
					  struct lcd_cus_ctrl_attr_config_s *attr_conf)
{
	char *propdata, *dt_addr = lcd_get_dt_addr();
	int node_ofst = lcd_get_dts_panel_node_ofst(pdrv->index);

	propdata = (char *)fdt_getprop(dt_addr, node_ofst, "clk_advanced", NULL);
	if (!propdata) {
		LCDERR("[%d]: failed to get clk_advanced\n", pdrv->index);
		return -1;
	}
	pdrv->config.timing.ss_freq = be32_to_cpup(((u32 *)propdata) + 0);
	pdrv->config.timing.ss_mode = be32_to_cpup(((u32 *)propdata) + 1);
	if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
		LCDPR("[%d]: %s: freq=%hu, mode=%hu\n",
			pdrv->index, CLK_ADV_PARSE, pdrv->config.timing.ss_freq,
			pdrv->config.timing.ss_mode);
	}

	return 0;
}

#define LCD_EXT_TIMING_MAX 8
static int lcd_cus_ctrl_parse_extend_tmg_dts(struct aml_lcd_drv_s *pdrv,
					     struct lcd_cus_ctrl_attr_config_s *attr_conf)
{
	struct lcd_detail_timing_s *ptiming;
	struct lcd_timing_s *tims = &pdrv->config.timing;
	char *propdata, snode[32], dbg_buf[128], *dt_addr = lcd_get_dt_addr();
	int node_ofst = lcd_get_dts_panel_node_ofst(pdrv->index);
	unsigned char etmg_idx, c_bit;

	if (!tims->timings[0] || node_ofst < 0)
		return -1;

	for (etmg_idx = 0; etmg_idx < LCD_EXT_TIMING_MAX; etmg_idx++) {
		memset(snode, 0, 32 * sizeof(char));
		sprintf(snode, "extend_tmg_%hu", etmg_idx);
		propdata = (char *)fdt_getprop(dt_addr, node_ofst, snode, NULL);
		if (!propdata)
			break;

		ptiming = lcd_timing_alloc(pdrv);
		if (!ptiming)
			break;
		memcpy(ptiming, tims->timings[0], sizeof(*ptiming));
		ptiming->ss_force = 0;

		ptiming->h_period    = be32_to_cpup(((u32 *)propdata) + 0);
		ptiming->h_active    = be32_to_cpup(((u32 *)propdata) + 1);
		ptiming->hsync_width = be32_to_cpup(((u32 *)propdata) + 2);
		ptiming->hsync_bp    = be32_to_cpup(((u32 *)propdata) + 3);
		ptiming->hsync_pol   = be32_to_cpup(((u32 *)propdata) + 4);
		ptiming->hsync_fp    = ptiming->h_period - ptiming->h_active -
						ptiming->hsync_width - ptiming->hsync_bp;
		ptiming->v_period    = be32_to_cpup(((u32 *)propdata) + 5);
		ptiming->v_active    = be32_to_cpup(((u32 *)propdata) + 6);
		ptiming->vsync_width = be32_to_cpup(((u32 *)propdata) + 7);
		ptiming->vsync_bp    = be32_to_cpup(((u32 *)propdata) + 8);
		ptiming->vsync_pol   = be32_to_cpup(((u32 *)propdata) + 9);
		ptiming->vsync_fp    = ptiming->v_period - ptiming->v_active -
						ptiming->vsync_width - ptiming->vsync_bp;

		c_bit = be32_to_cpup(((u32 *)propdata) + 10);
		ptiming->pixel_clk = be32_to_cpup(((u32 *)propdata) + 13);

		memset(snode, 0, 32 * sizeof(char));
		sprintf(snode, "extend_tmg_%hu_frame_rate", etmg_idx);
		propdata = (char *)fdt_getprop(dt_addr, node_ofst, snode, NULL);
		if (propdata) {
			ptiming->frame_rate_min = be32_to_cpup(((u32 *)propdata) + 0);
			ptiming->frame_rate_max = be32_to_cpup(((u32 *)propdata) + 1);
		}

		memset(snode, 0, 32 * sizeof(char));
		sprintf(snode, "extend_tmg_%hu_range_setting", etmg_idx);
		propdata = (char *)fdt_getprop(dt_addr, node_ofst, snode, NULL);
		if (propdata) {
			ptiming->h_period_min = be32_to_cpup(((u32 *)propdata) + 0);
			ptiming->h_period_max = be32_to_cpup(((u32 *)propdata) + 1);
			ptiming->v_period_min = be32_to_cpup(((u32 *)propdata) + 2);
			ptiming->v_period_max = be32_to_cpup(((u32 *)propdata) + 3);
			ptiming->pclk_min     = be32_to_cpup(((u32 *)propdata) + 4);
			ptiming->pclk_max     = be32_to_cpup(((u32 *)propdata) + 5);
		} else {
			ptiming->h_period_min = ptiming->h_period;
			ptiming->h_period_max = ptiming->h_period;
			ptiming->v_period_min = ptiming->v_period;
			ptiming->v_period_max = ptiming->v_period;
			ptiming->pclk_min     = ptiming->pixel_clk;
			ptiming->pclk_max     = ptiming->pixel_clk;
		}
		ptiming->fr_adjust_type = propdata ? 3 : 0xff;
		ptiming->switch_type = attr_conf->attr_flag;

		lcd_clk_frame_rate_init(ptiming);
		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
			memset(dbg_buf, 0, sizeof(char) * 128);
			dtimg_info_add(dbg_buf, ptiming, c_bit);
			LCDPR("[%d]: %s: timing[%d]: %s\n",
				pdrv->index, EXT_TMG_PARSE, etmg_idx, dbg_buf);
		}

		lcd_config_timing_check(pdrv, ptiming);
	}
	return 0;
}

int lcd_cus_ctrl_load_from_dts(struct aml_lcd_drv_s *pdrv)
{
	int para_size, node_ofst;
	char *dt_addr = lcd_get_dt_addr();
	char *propdata, node[25];
	unsigned char cus_idx, cus_type;
	struct lcd_cus_ctrl_attr_config_s cus_cfg;
	int ret = 0;

	node_ofst = lcd_get_dts_panel_node_ofst(pdrv->index);

	if (node_ofst < 0)
		return -1;

	for (cus_idx = 0; cus_idx < LCD_CUS_CTRL_ATTR_CNT_MAX; cus_idx++) {
		sprintf(node, "cus_ctrl_%hu_attr", cus_idx);
		propdata = (char *)fdt_getprop(dt_addr, node_ofst, node, &para_size);
		if (!propdata)
			break;

		cus_cfg.attr_index = cus_idx;
		cus_cfg.param_flag = 0;
		cus_cfg.param_size = 1;
		cus_cfg.priv_sel = 0;

		cus_type = be32_to_cpup(((u32 *)propdata) + 0);
		cus_cfg.attr_type = cus_type;
		switch (cus_type) {
		case LCD_CUS_CTRL_TYPE_EXTEND_TMG:
			cus_cfg.attr_flag = be32_to_cpup(((u32 *)propdata) + 1);
			ret = lcd_cus_ctrl_parse_extend_tmg_dts(pdrv, &cus_cfg);
			break;
		case LCD_CUS_CTRL_TYPE_CLK_ADV:
			ret = lcd_cus_ctrl_parse_clk_adv_dts(pdrv, &cus_cfg);
			break;
		default:
			LCDERR("[%d]: %s: invalid cus_type: %d\n",
				pdrv->index, __func__, cus_type);
			break;
		}
	}

	return ret;
}

#ifdef CONFIG_CMD_AML_MODEL
static int lcd_cus_ctrl_attr_parse_ufr_ini(struct aml_lcd_drv_s *pdrv,
		void *inip, void *psec, struct lcd_cus_ctrl_attr_config_s *attr_conf)
{
	struct lcd_detail_timing_s *ptiming;
	struct lcd_timing_s *tims = &pdrv->config.timing;
	unsigned int temp;

	if (!tims->timings[0])
		return -1;

	ptiming = lcd_timing_alloc(pdrv);
	if (!ptiming)
		return -1;

	memcpy((void *)ptiming, (void *)tims->timings[0], sizeof(*ptiming));
	ptiming->ss_force = 0;

	temp = lcd_ini_get_val(inip, psec, "ufr_vtotal_min", 0);
	if (temp == 0)
		temp = lcd_ini_get_val(inip, psec, "ctrl_attr_0_parm0", 0);
	if (temp)
		ptiming->v_period_min = temp;

	temp = lcd_ini_get_val(inip, psec, "ufr_vtotal_max", 0);
	if (temp == 0)
		temp = lcd_ini_get_val(inip, psec, "ctrl_attr_0_parm1", 0);
	if (temp)
		ptiming->v_period_max = temp;

	temp = lcd_ini_get_val(inip, psec, "ufr_frame_rate_min", 0);
	if (temp)
		ptiming->frame_rate_min = temp;
	temp = lcd_ini_get_val(inip, psec, "ufr_frame_rate_max", 0);
	if (temp)
		ptiming->frame_rate_max = temp;

	temp = lcd_ini_get_val(inip, psec, "ufr_vpw", 0);
	if (temp)
		ptiming->vsync_width = temp;
	temp = lcd_ini_get_val(inip, psec, "ufr_vbp", 0);
	if (temp)
		ptiming->vsync_bp = temp;

	ptiming->v_active /= 2;
	ptiming->v_period /= 2;
	ptiming->hsync_fp = ptiming->h_period - ptiming->h_active -
			ptiming->hsync_width - ptiming->hsync_bp;
	ptiming->vsync_fp = ptiming->v_period - ptiming->v_active -
			ptiming->vsync_width - ptiming->vsync_bp;
	ptiming->switch_type = attr_conf->attr_flag;
	lcd_clk_frame_rate_init(ptiming);
	if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
		LCDPR("[%d]: %s: %dx%dp%dhz\n",
			pdrv->index, UFR_TMG_PARSE,
			ptiming->h_active, ptiming->v_active, ptiming->frame_rate);
	}

	lcd_config_timing_check(pdrv, ptiming);

	return 0;
}

static int lcd_cus_ctrl_attr_parse_dfr_ini(struct aml_lcd_drv_s *pdrv,
		void *inip, void *psec, struct lcd_cus_ctrl_attr_config_s *attr_conf)
{
	struct lcd_detail_timing_s *ptiming, tmg_tmp;
	struct lcd_timing_s *tims = &pdrv->config.timing;
	char str[30];
	unsigned int temp, tmg_index = 0;
	int i;

	if (!tims->timings[0])
		return -1;

	for (i = 0; i < 15; i++) {
		memcpy((void *)&tmg_tmp, (void *)tims->timings[0], sizeof(tmg_tmp));

		sprintf(str, "dfr_fr_%d_tmg_index", i);
		tmg_index = lcd_ini_get_val(inip, psec, str, 0xffff);
		if (tmg_index == 0xffff)
			break;
		if (tmg_index > 15) {
			LCDERR("[%d]: %s: %s error: %d\n",
				pdrv->index, DFR_TMG_PARSE, str, tmg_index);
			return -1;
		}

		sprintf(str, "dfr_fr_%d_frame_rate", i);
		tmg_tmp.frame_rate = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_tmp.frame_rate == 0)
			break;

		sprintf(str, "dfr_fr_%d_frame_rate_min", i);
		tmg_tmp.frame_rate_min = lcd_ini_get_val(inip, psec, str, 0);

		sprintf(str, "dfr_fr_%d_frame_rate_max", i);
		tmg_tmp.frame_rate_max = lcd_ini_get_val(inip, psec, str, 0);

		if (tmg_index) {
			sprintf(str, "dfr_tmg_%d_vtotal", tmg_index);
			tmg_tmp.v_period = lcd_ini_get_val(inip, psec, str, 0);
			if (tmg_tmp.v_period == 0)
				break;

			sprintf(str, "dfr_tmg_%d_vtotal_min", i);
			tmg_tmp.v_period_min = lcd_ini_get_val(inip, psec, str, 0);
			if (tmg_tmp.v_period_min == 0)
				break;

			sprintf(str, "dfr_tmg_%d_vtotal_max", i);
			tmg_tmp.v_period_max = lcd_ini_get_val(inip, psec, str, 0);
			if (tmg_tmp.v_period_max == 0)
				break;

			sprintf(str, "dfr_tmg_%d_vpw", i);
			temp = lcd_ini_get_val(inip, psec, str, 0);
			if (temp)
				tmg_tmp.vsync_width = temp;

			sprintf(str, "dfr_tmg_%d_vbp", i);
			temp = lcd_ini_get_val(inip, psec, str, 0);
			if (temp == 0)
				tmg_tmp.vsync_bp = temp;
		}

		ptiming = lcd_timing_alloc(pdrv);
		if (!ptiming)
			return -1;

		memcpy((void *)ptiming, (void *)&tmg_tmp, sizeof(*ptiming));
		ptiming->ss_force = 0;

		ptiming->vsync_fp = ptiming->v_period - ptiming->v_active -
			ptiming->vsync_width - ptiming->vsync_bp;
		ptiming->pixel_clk = ptiming->frame_rate *
			ptiming->h_period * ptiming->v_period;
		ptiming->switch_type = attr_conf->attr_flag;
		lcd_clk_frame_rate_init(ptiming);
		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
			LCDPR("[%d]: %s: dfr[%d]: %dx%dp%dhz\n",
				pdrv->index, DFR_TMG_PARSE, i,
				ptiming->h_active, ptiming->v_active, ptiming->frame_rate);
		}

		lcd_config_timing_check(pdrv, ptiming);
	}

	return 0;
}

static int lcd_cus_ctrl_attr_parse_extend_tmg_ini(struct aml_lcd_drv_s *pdrv,
		void *inip, void *psec, struct lcd_cus_ctrl_attr_config_s *attr_conf)
{
	struct lcd_detail_timing_s *ptiming, tmg_temp;
	struct lcd_timing_s *tims = &pdrv->config.timing;
	char str[30];
	int i;

	if (!tims->timings[0]) {
		LCDERR("%s: no dft_timing, exit\n", EXT_TMG_PARSE);
		return -1;
	}

	for (i = 0;  i < 15; i++) {
		memcpy((void *)&tmg_temp, (void *)tims->timings[0], sizeof(tmg_temp));

		sprintf(str, "extend_tmg_%d_hactive", i);
		tmg_temp.h_active = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.h_active == 0)
			break;
		sprintf(str, "extend_tmg_%d_vactive", i);
		tmg_temp.v_active = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.v_active == 0)
			break;
		sprintf(str, "extend_tmg_%d_htotal", i);
		tmg_temp.h_period = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.h_period == 0)
			break;
		sprintf(str, "extend_tmg_%d_vtotal", i);
		tmg_temp.v_period = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.v_period == 0)
			break;
		sprintf(str, "extend_tmg_%d_hpw", i);
		tmg_temp.hsync_width = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.hsync_width == 0)
			break;
		sprintf(str, "extend_tmg_%d_hbp", i);
		tmg_temp.hsync_bp = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.hsync_bp == 0)
			break;
		sprintf(str, "extend_tmg_%d_hs_pol", i);
		tmg_temp.hsync_pol = lcd_ini_get_val(inip, psec, str, 0xffff);
		if (tmg_temp.hsync_pol == 0xffff)
			break;
		sprintf(str, "extend_tmg_%d_vpw", i);
		tmg_temp.vsync_width = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.vsync_width == 0)
			break;
		sprintf(str, "extend_tmg_%d_vbp", i);
		tmg_temp.vsync_bp = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.vsync_bp == 0)
			break;
		sprintf(str, "extend_tmg_%d_vs_pol", i);
		tmg_temp.vsync_pol = lcd_ini_get_val(inip, psec, str, 0xffff);
		if (tmg_temp.vsync_pol == 0xffff)
			break;
		sprintf(str, "extend_tmg_%d_fr_adj_type", i);
		tmg_temp.fr_adjust_type = lcd_ini_get_val(inip, psec, str, 0xffff);
		if (tmg_temp.fr_adjust_type == 0xffff)
			break;
		sprintf(str, "extend_tmg_%d_pixel_clk", i);
		tmg_temp.pixel_clk = lcd_ini_get_val(inip, psec, str, 0xffffffff);
		if (tmg_temp.pixel_clk == 0xffffffff)
			break;

		sprintf(str, "extend_tmg_%d_htotal_min", i);
		tmg_temp.h_period_min = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.h_period_min == 0)
			break;
		sprintf(str, "extend_tmg_%d_htotal_max", i);
		tmg_temp.h_period_max = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.h_period_max == 0)
			break;
		sprintf(str, "extend_tmg_%d_vtotal_min", i);
		tmg_temp.v_period_min = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.v_period_min == 0)
			break;
		sprintf(str, "extend_tmg_%d_vtotal_max", i);
		tmg_temp.v_period_max = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.v_period_max == 0)
			break;
		sprintf(str, "extend_tmg_%d_frame_rate_min", i);
		tmg_temp.frame_rate_min = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.frame_rate_min == 0)
			break;
		sprintf(str, "extend_tmg_%d_frame_rate_max", i);
		tmg_temp.frame_rate_max = lcd_ini_get_val(inip, psec, str, 0);
		if (tmg_temp.frame_rate_max == 0)
			break;
		sprintf(str, "extend_tmg_%d_pclk_min", i);
		tmg_temp.pclk_min = lcd_ini_get_val(inip, psec, str, 0);
		sprintf(str, "extend_tmg_%d_pclk_max", i);
		tmg_temp.pclk_max = lcd_ini_get_val(inip, psec, str, 0);

		ptiming = lcd_timing_alloc(pdrv);
		if (!ptiming) {
			LCDERR("%s: ptiming alloc failed, exit\n", EXT_TMG_PARSE);
			return -1;
		}
		memcpy((void *)ptiming, (void *)&tmg_temp, sizeof(*ptiming));
		ptiming->ss_force = 0;

		ptiming->hsync_fp = ptiming->h_period - ptiming->h_active -
			ptiming->hsync_width - ptiming->hsync_bp;
		ptiming->vsync_fp = ptiming->v_period - ptiming->v_active -
			ptiming->vsync_width - ptiming->vsync_bp;
		ptiming->switch_type = attr_conf->attr_flag;

		lcd_clk_frame_rate_init(ptiming);
		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
			LCDPR("[%d]: %s: extend_tmg[%d]: %dx%dp%dhz\n",
				pdrv->index, EXT_TMG_PARSE, i,
				ptiming->h_active, ptiming->v_active, ptiming->frame_rate);
		}

		lcd_config_timing_check(pdrv, ptiming);
	}

	return 0;
}

static int lcd_cus_ctrl_attr_parse_clk_adv_ini(struct aml_lcd_drv_s *pdrv,
		void *inip, void *psec, struct lcd_cus_ctrl_attr_config_s *attr_conf)
{
	unsigned int temp;

	if (attr_conf->attr_flag & (1 << 0)) {
		temp = lcd_ini_get_val(inip, psec, "ss_freq", 0xffff);
		if (temp != 0xffff)
			pdrv->config.timing.ss_freq = temp;
		temp = lcd_ini_get_val(inip, psec, "ss_mode", 0xffff);
		if (temp != 0xffff)
			pdrv->config.timing.ss_mode = temp;
	}

	return 0;
}

static int lcd_cus_ctrl_attr_parse_tuning_attr_ini(struct aml_lcd_drv_s *pdrv,
		void *inip, void *psec, struct lcd_cus_ctrl_attr_config_s *attr_conf)
{
	struct phy_config_s *phy_cfg;
	struct phy_attr_s *phy, tmp_phy;
	void *tuning_sec;
	char sec_str[16], key_str[16];
	unsigned short lane_cnt;
	unsigned int temp;
	int i, j;

	if (!pdrv->config.phy_cfg.phys[0])
		return -1;

	tuning_sec = lcd_ini_get_section(inip, "lane_sel_Attr");
	if (!tuning_sec) {
		LCDERR("[%d]: %s: not find lane_sel_Attr\n", pdrv->index, TUNING_ATTR_PARSE);
		return -1;
	}

	lane_cnt = lcd_ini_get_val(inip, tuning_sec, "lane_count", 0);
	if (lane_cnt == 0)
		return -1;
	if (lane_cnt > CH_LANE_MAX) {
		LCDERR("[%d]: %s: lane_cnt %d error\n", pdrv->index, TUNING_ATTR_PARSE, lane_cnt);
		return -1;
	}

	phy_cfg = &pdrv->config.phy_cfg;
	phy_cfg->lane_num = lane_cnt;
	for (i = 0; i < lane_cnt; i++) {
		sprintf(key_str, "ch%u_sel", i);
		temp = lcd_ini_get_val(inip, tuning_sec, key_str, 0xffff);
		if (temp == 0xffff)
			goto lcd_cus_parse_phy_err;
		phy_cfg->ch_ctrl[i].sel = temp;

		sprintf(key_str, "ch%u_phase", i);
		phy_cfg->ch_ctrl[i].phase_sel = lcd_ini_get_val(inip, tuning_sec, key_str, 0xff);

		phy_cfg->ch_ctrl[i].pn_swap = 0; //reversed

		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
			LCDPR("%s: lane[%d]: sel=0x%x, pn_swap=%d, phase_sel=0x%x\n",
			      TUNING_ATTR_PARSE, i, phy_cfg->ch_ctrl[i].sel,
			      phy_cfg->ch_ctrl[i].pn_swap, phy_cfg->ch_ctrl[i].phase_sel);
		}
	}

	for (i = 0; i < MAX_NUM_PHY_CFGS; i++) {
		memcpy((void *)&tmp_phy, (void *)phy_cfg->phys[0], sizeof(tmp_phy));

		if (i == 0)
			sprintf(sec_str, "tuning_Attr");
		else
			sprintf(sec_str, "tuning_Attr%d", i);
		tuning_sec = lcd_ini_get_section(inip, sec_str);
		if (!tuning_sec) {
			if (i == 0) {
				LCDERR("[%d]: %s: not find %s\n",
					pdrv->index, TUNING_ATTR_PARSE, sec_str);
			}
			break;
		}

		sprintf(key_str, "phy_clk");
		tmp_phy.phy_clk = lcd_ini_get_val(inip, tuning_sec, key_str, 0xffffffff);
		if (tmp_phy.phy_clk == 0xffffffff)
			goto lcd_cus_parse_phy_err;
		//tmp_phy.phy_clk_min  //reversed
		//tmp_phy.phy_clk_max  //reversed

		sprintf(key_str, "ss_level");
		tmp_phy.ss.level = lcd_ini_get_val(inip, tuning_sec, key_str, 0xffff);
		if (tmp_phy.ss.level == 0xffff)
			goto lcd_cus_parse_phy_err;

		tmp_phy.ss.freq = lcd_ini_get_val(inip, tuning_sec, "ss_frequency", 0);
		tmp_phy.ss.mode = lcd_ini_get_val(inip, tuning_sec, "ss_mode", 0);

		if (pdrv->config.basic.lcd_type == LCD_MLVDS) {
			sprintf(key_str, "mlvds_clk_phase");
			tmp_phy.clk_phase = lcd_ini_get_val(inip, tuning_sec, key_str, 0xffffffff);
			if (tmp_phy.clk_phase == 0xffffffff)
				goto lcd_cus_parse_phy_err;
		}

		sprintf(key_str, "vswing");
		tmp_phy.vswing = lcd_ini_get_val(inip, tuning_sec, key_str, 0xffffffff);
		if (tmp_phy.vswing == 0xffffffff)
			goto lcd_cus_parse_phy_err;
		sprintf(key_str, "vcm");
		tmp_phy.vcm = lcd_ini_get_val(inip, tuning_sec, key_str, 0xffffffff);
		if (tmp_phy.vcm == 0xffffffff)
			goto lcd_cus_parse_phy_err;
		sprintf(key_str, "ref_bias");
		tmp_phy.ref_bias = lcd_ini_get_val(inip, tuning_sec, key_str, 0xffffffff);
		sprintf(key_str, "odt");
		tmp_phy.odt = lcd_ini_get_val(inip, tuning_sec, key_str, 0xffffffff);
		if (tmp_phy.odt == 0xffffffff)
			goto lcd_cus_parse_phy_err;
		sprintf(key_str, "cv_mode");
		tmp_phy.cv_mode = lcd_ini_get_val(inip, tuning_sec, key_str, 0xffffffff);
		if (tmp_phy.cv_mode == 0xffffffff)
			goto lcd_cus_parse_phy_err;

		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
			LCDPR("%s: vswing=0x%x, vcm=0x%x, bias=0x%x, odt=0x%x, cv_mode=%d\n",
				TUNING_ATTR_PARSE, tmp_phy.vswing, tmp_phy.vcm,
				tmp_phy.ref_bias, tmp_phy.odt,
				tmp_phy.cv_mode);
		}

		for (j = 0; j < lane_cnt; j++) {
			sprintf(key_str, "ch%u_amp", i);
			tmp_phy.lane[j].amp = lcd_ini_get_val(inip, tuning_sec,
							key_str, 0xffffffff);
			if (tmp_phy.lane[j].amp == 0xffff)
				goto lcd_cus_parse_phy_err;
			sprintf(key_str, "ch%u_preem", i);
			tmp_phy.lane[j].preem = lcd_ini_get_val(inip, tuning_sec,
							key_str, 0xffffffff);
			if (tmp_phy.lane[j].preem == 0xffff)
				goto lcd_cus_parse_phy_err;
			if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
				LCDPR("%s: lane[%d]: preem=0x%x, amp=0x%x\n",
					TUNING_ATTR_PARSE, i,
					tmp_phy.lane[j].preem, tmp_phy.lane[j].amp);
			}
		}

		phy = lcd_phy_alloc(pdrv);
		if (!phy)
			return -1;
		memcpy((void *)phy, (void *)&tmp_phy, sizeof(*phy));

		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
			LCDPR("%s: tuning_param[%d]: phy_clk:%d, lane_cnt:%d\n",
				TUNING_ATTR_PARSE, i,
				tmp_phy.phy_clk, lane_cnt);
		}
	}

	if (phy_cfg->phys[0] && phy_cfg->phys[1] &&
	    phy_cfg->phys[0]->phy_clk == phy_cfg->phys[1]->phy_clk) {
		free(phy_cfg->phys[0]);
		for (i = 0; i < phy_cfg->group_num - 1; i++)
			phy_cfg->phys[i] = phy_cfg->phys[i + 1];
		phy_cfg->phys[phy_cfg->group_num - 1] = NULL;
		phy_cfg->group_num--;
		phy_cfg->act_phy = phy_cfg->phys[0];
	}

	return 0;

lcd_cus_parse_phy_err:
	LCDERR("[%d]: %s: %s error\n", pdrv->index, TUNING_ATTR_PARSE, key_str);
	return -1;
}

static int lcd_cus_ctrl_attr_parse_tcon_sw_pol_ini(struct aml_lcd_drv_s *pdrv,
		void *inip, void *psec, struct lcd_cus_ctrl_attr_config_s *attr_conf)
{
	return 0;
}

static int lcd_cus_ctrl_attr_parse_tcon_sw_pdf_ini(struct aml_lcd_drv_s *pdrv,
		void *inip, void *psec, struct lcd_cus_ctrl_attr_config_s *attr_conf)
{
	return 0;
}

int lcd_cus_ctrl_load_from_ini(struct aml_lcd_drv_s *pdrv, void *inip, void *psec,
			       unsigned char version)
{
	struct lcd_cus_ctrl_attr_config_s attr_conf;
	unsigned int ctrl_en, ctrl_attr;
	unsigned int i;
	char pr_buf[128], str[32];
	int ret;

	if (version < 2)
		return 0;

	ctrl_en = lcd_ini_get_val(inip, psec, "ctrl_attr_en", 0);
	if (ctrl_en == 0)
		ctrl_en = lcd_ini_get_val(inip, psec, "ctrl_attr_flag", 0);
	if (ctrl_en == 0)
		return 0;

	if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL)
		LCDPR("[%d]: %s: ctrl_en=0x%x\n", pdrv->index, __func__, ctrl_en);

	for (i = 0; i < LCD_CUS_CTRL_ATTR_CNT_MAX; i++) {
		if ((ctrl_en & (1 << i)) == 0)
			continue;

		memset(&attr_conf, 0, sizeof(attr_conf));

		sprintf(str, "ctrl_attr_%d", i);
		ctrl_attr = lcd_ini_get_val(inip, psec, str, 0xffff);
		attr_conf.attr_index = i;
		attr_conf.attr_flag = ctrl_attr & 0xf;
		attr_conf.param_flag = (ctrl_attr >> 4) & 0xf;
		attr_conf.attr_type = (ctrl_attr >> 8) & 0xff;

		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
			sprintf(pr_buf, "attr_type=%x, attr_flag=%d, param_flag=%d",
				attr_conf.attr_type,
				attr_conf.attr_flag,
				attr_conf.param_flag);
			LCDPR("[%d]: %s: attr[%d]: %s\n", pdrv->index, __func__, i, pr_buf);
		}

		switch (attr_conf.attr_type) {
		case LCD_CUS_CTRL_TYPE_UFR:
			ret = lcd_cus_ctrl_attr_parse_ufr_ini(pdrv, inip, psec, &attr_conf);
			break;
		case LCD_CUS_CTRL_TYPE_DFR:
			ret = lcd_cus_ctrl_attr_parse_dfr_ini(pdrv, inip, psec, &attr_conf);
			break;
		case LCD_CUS_CTRL_TYPE_EXTEND_TMG:
			ret = lcd_cus_ctrl_attr_parse_extend_tmg_ini(pdrv, inip, psec, &attr_conf);
			break;
		case LCD_CUS_CTRL_TYPE_CLK_ADV:
			ret = lcd_cus_ctrl_attr_parse_clk_adv_ini(pdrv, inip, psec, &attr_conf);
			break;
		case LCD_CUS_CTRL_TYPE_TUNING_ATTR:
			if (version < 3) {
				ret = -1;
				LCDERR("[%d]: %s, invalid tuning_attr with ukey_ver %d\n",
					pdrv->index, __func__, version);
				break;
			}
			ret = lcd_cus_ctrl_attr_parse_tuning_attr_ini(pdrv, inip, psec, &attr_conf);
			break;
		case LCD_CUS_CTRL_TYPE_TCON_SW_POL:
			ret = lcd_cus_ctrl_attr_parse_tcon_sw_pol_ini(pdrv, inip, psec, &attr_conf);
			break;
		case LCD_CUS_CTRL_TYPE_TCON_SW_PDF:
			ret = lcd_cus_ctrl_attr_parse_tcon_sw_pdf_ini(pdrv, inip, psec, &attr_conf);
			break;
		default:
			LCDERR("[%d]: %s: invalid attr_type: 0x%x\n",
				pdrv->index, __func__, attr_conf.attr_type);
			goto lcd_cus_ctrl_load_from_ini_err;
		}
		if (ret)
			goto lcd_cus_ctrl_load_from_ini_err;
	}

	return 0;

lcd_cus_ctrl_load_from_ini_err:
	return -1;
}
#endif
