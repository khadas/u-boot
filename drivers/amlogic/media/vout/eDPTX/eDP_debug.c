// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <malloc.h>
#include <amlogic/media/vout/eDPTX/eDPTX.h>
#include <amlogic/media/vout/eDPTX/DPCD_REG.h>
#include "eDP_regs.h"
#include "eDP_common.h"
#include "eDP_debug.h"
#include <amlogic/clk_measure.h>

static void dptx_act_timing_info_print(struct edptx_drv_s *edp)
{
	printf("Act Timing:\n"
		"  H: period:%4u act:%4u blank:%3u bp:%3u sync:%3u fp:%3u\n"
		"  V: period:%4u act:%4u blank:%3u bp:%3u sync:%3u fp:%3u\n"
		"  PCLK:%uHZ, fr:%u.%03uhz\n",
		edp->act_timing.h_period,
		edp->act_timing.h_act,
		edp->act_timing.h_blank,
		edp->act_timing.h_bp,
		edp->act_timing.h_pw,
		edp->act_timing.h_fp,
		edp->act_timing.v_period,
		edp->act_timing.v_act,
		edp->act_timing.v_blank,
		edp->act_timing.v_bp,
		edp->act_timing.v_pw,
		edp->act_timing.v_fp,
		edp->act_timing.pclk,
		edp->act_timing.fr1000 / 1000, edp->act_timing.fr1000 % 1000);
	printf("\n");
}

static void dptx_link_cfg_info_print(struct edptx_drv_s *edp)
{
	uint8_t port;

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		printf("[%u]: max_link: %u-lane %uMHz, act_link: %u-lane %uMHz\n", port,
			edp->sink.cap.max_lane_count,
			edp->sink.cap.max_link_rate * 270,
			edp->sink.link[port].lane_count, edp->sink.link[port].link_rate * 270);

		printf("DACP_support    %u\n"
			"sync_clk_mode   %u\n",
			edp->sink.cap.DACP_support,
			edp->sink.cap.sync_clk_mode);
	}
}

static void edptx_phy_cfg_info_print(struct edptx_drv_s *edp)
{
	struct edptx_phy_cfg_s *phy_ctl = &edp->phy_cfg;
	struct edptx_panel_data_s *p_cfg = &edp->sink.panel_data;
	const char *lane_name[5] = {"AUX", "L-0", "L-1", "L-2", "L-3"};
	uint8_t i;

	printf("PHY status:\n"
		" global vswing : 0x%x\n", phy_ctl->vswing);

	printf("Lane en sel P/N   Amp  Emp  Vcm\n");
	for (i = 0; i < edp->sink.panel_data.eDP.port_count * 5; i++) {
		printf(" %c:%s: %u  %2u   %u  0x%02x|0x%02x|0x%02x\n",
			'A' + i / 5, lane_name[i % 5],
			p_cfg->ch_ctrl[0].en, p_cfg->ch_ctrl[0].sel, p_cfg->ch_ctrl[0].pn_swap,
			phy_ctl->lane[0].amp, phy_ctl->lane[0].preem, (uint8_t)0);
	}
	// for (i = 0; i < ; i++) {
	// 	printf(" %c:%s: en:%u sel:%u pn-swap:%u amp:0x%x preem:0x%x, post:0x%x\n",
	// 		'A' + i / 5, lane_name[i % 5],
	// 		p_cfg->ch_ctrl[0].en, p_cfg->ch_ctrl[0].sel, p_cfg->ch_ctrl[0].pn_swap,
	// 		phy_ctl->lane[0].amp, phy_ctl->lane[0].preem, 0);
	// }

	printf("\n");
}

static void edptx_clk_info_print(struct edptx_drv_s *edp)
{
#if defined(CONFIG_MESON_A9)
	uint8_t i;
	uint16_t clk_idx_a9[] = {
		51, 52, 53, 50, 56, 86, 87, 90, 91, 130, 138, 139, 140, 141, 144, 145,
	};

	for (i = 0; i < ARRAY_SIZE(clk_idx_a9); i++)
		clk_msr(clk_idx_a9[i]);
#endif
	printf("\n");
}

void edptx_info_print(struct edptx_drv_s *edp)
{
	eDP_PR(edp, "eDPTX driver version: %s", DPTX_DRV_VERSION);

	edptx_phy_cfg_info_print(edp);

	edptx_clk_info_print(edp);

	//dptx_venc_info_print(edp);

	//dptx_vmode_info_print(edp);

	dptx_act_timing_info_print(edp);

	dptx_link_cfg_info_print(edp);
}

#if defined(CONFIG_MESON_T7) || defined(CONFIG_MESON_T7C)
static struct edptx_debug_info_reg_s dptx_debug_info_reg_t7_0 = {
	.reg_pll        = dptx_regs_pll_t7_0,
	.reg_clk        = dptx_regs_clk_t7_0,
	.reg_combo_dphy = dptx_regs_combo_dphy_t7_0,
	.reg_encl       = dptx_reg_venc_t7,
	.reg_encl_if    = dptx_reg_venc_if_t7,
	.reg_encl_data  = dptx_reg_venc_data_t7,
	.reg_vpu        = dptx_reg_vpu_t7,
	.reg_analog_phy = dptx_regs_analog_phy_t7,
	.reg_dptx_IP    = dptx_reg_dptx_IP,
};

static struct edptx_debug_info_reg_s dptx_debug_info_reg_t7_1 = {
	.reg_pll        = dptx_regs_pll_t7_1,
	.reg_clk        = dptx_regs_clk_t7_1,
	.reg_combo_dphy = dptx_regs_combo_dphy_t7_1,
	.reg_encl       = dptx_reg_venc_t7,
	.reg_encl_if    = dptx_reg_venc_if_t7,
	.reg_encl_data  = dptx_reg_venc_data_t7,
	.reg_vpu        = dptx_reg_vpu_t7,
	.reg_analog_phy = dptx_regs_analog_phy_t7,
	.reg_dptx_IP    = dptx_reg_dptx_IP,
};
#endif

#if defined(CONFIG_MESON_A9)
static struct edptx_debug_info_reg_s dptx_debug_info_reg_a9_0 = {
	.reg_pll        = dptx_regs_pll_a9_0,
	.reg_clk        = dptx_regs_clk_a9_0,
	.reg_combo_dphy = dptx_regs_combo_dphy_a9_0,
	.reg_encl       = dptx_reg_venc_a9,
	.reg_encl_if    = dptx_reg_venc_if_a9,
	.reg_encl_data  = dptx_reg_venc_data_a9,
	.reg_vpu        = dptx_reg_vpu_a9,
	.reg_analog_phy = dptx_regs_analog_phy_a9,
	.reg_dptx_IP    = dptx_reg_dptx_IP_a9,
};
#endif

static void edptx_regs_pr(struct edptx_drv_s *edp, uint8_t port,
			uint8_t reg_t, struct reg_sets_s *reg_sets)
{
	uint8_t idx, str_pos = 0, reg_temp = 0;
	uint32_t reg_addr = 0, reg_val = 0;

	for (idx = 0; reg_sets[idx].addr != DPTX_REG_END; idx++) {
		if (strlen(reg_sets[idx].name) > str_pos)
			str_pos = strlen(reg_sets[idx].name);
	}
	str_pos++;

	printf("%s regs:\n", dptx_reg_type_name[reg_t]);

	for (idx = 0; reg_sets[idx].addr != DPTX_REG_END; idx++) {
		switch (reg_t) {
		case DPTC_REG_TYPE_VENC:
			reg_addr = reg_sets[idx].addr + edp->data->offset_venc;
			reg_val  = edp_vcbus_read(reg_addr);
			break;
		case DPTC_REG_TYPE_VENC_IF:
			reg_addr = reg_sets[idx].addr + edp->data->offset_venc_if;
			reg_val  = edp_vcbus_read(reg_addr);
			break;
		case DPTC_REG_TYPE_VENC_DATA:
			reg_addr = reg_sets[idx].addr + edp->data->offset_venc_data;
			reg_val  = edp_vcbus_read(reg_addr);
			break;
		case DPTC_REG_TYPE_VPU:
			reg_addr = reg_sets[idx].addr;
			reg_val  = edp_vcbus_read(reg_addr);
			break;
		case DPTC_REG_TYPE_PLL:
		case DPTC_REG_TYPE_PHY:
			reg_addr = reg_sets[idx].addr;
			reg_val  = edp_ana_read(reg_addr);
			break;
		case DPTC_REG_TYPE_CLK:
			reg_addr = reg_sets[idx].addr;
			reg_val  = edp_clk_read(reg_addr);
			break;
		case DPTC_REG_TYPE_DP_IP:
			reg_addr = reg_sets[idx].addr;
			reg_val  = edp_ip_reg_read(edp, port, reg_addr);
			break;
		case DPTC_REG_TYPE_COMBO_DPHY:
			reg_addr = reg_sets[idx].addr;
			reg_val  = edp_combo_dphy_read(reg_addr);
			break;
		case DPTC_REG_TYPE_DPCD_RECEIVER_CAP:
		case DPTC_REG_TYPE_DPCD_LINK_CONFIG:
		case DPTC_REG_TYPE_DPCD_LINK_STATUS:
			if (edptx_if_aux_read(edp, port, reg_sets[idx].addr, 1, &reg_temp))
				break;
			reg_addr = reg_sets[idx].addr;
			reg_val = reg_temp;
			break;
		default:
			reg_addr = 0;
			reg_val  = 0;
			break;
		}
		printf("%-*s [0x%08x]= 0x%08x\n", str_pos, reg_sets[idx].name, reg_addr, reg_val);
	}
}

void edptx_reg_print(struct edptx_drv_s *edp)
{
	struct edptx_debug_info_reg_s *debug_info_reg = NULL;
	uint8_t port = 0;

	switch (edp->data->chip_type) {
#if defined(CONFIG_MESON_T7) || defined(CONFIG_MESON_T7C)
	case eDPTX_CHIP_T7:
		if (edp->idx == 0)
			debug_info_reg = &dptx_debug_info_reg_t7_0;
		else if (edp->idx == 1)
			debug_info_reg = &dptx_debug_info_reg_t7_1;
		else
			return;
		break;
#endif
#if defined(CONFIG_MESON_A9)
	case eDPTX_CHIP_A9:
		debug_info_reg = &dptx_debug_info_reg_a9_0;
		break;
#endif
	default:
		return;
	}

	eDP_PR(edp, "eDPTX driver regs:");

	if (debug_info_reg->reg_pll)
		edptx_regs_pr(edp, port, DPTC_REG_TYPE_PLL, debug_info_reg->reg_pll);

	if (debug_info_reg->reg_clk)
		edptx_regs_pr(edp, port, DPTC_REG_TYPE_CLK, debug_info_reg->reg_clk);

	if (debug_info_reg->reg_combo_dphy)
		edptx_regs_pr(edp, port, DPTC_REG_TYPE_COMBO_DPHY, debug_info_reg->reg_combo_dphy);

	if (debug_info_reg->reg_encl)
		edptx_regs_pr(edp, port, DPTC_REG_TYPE_VENC, debug_info_reg->reg_encl);

	if (debug_info_reg->reg_encl_if)
		edptx_regs_pr(edp, port, DPTC_REG_TYPE_VENC_IF, debug_info_reg->reg_encl_if);

	if (debug_info_reg->reg_encl_data)
		edptx_regs_pr(edp, port, DPTC_REG_TYPE_VENC_DATA, debug_info_reg->reg_encl_data);

	if (debug_info_reg->reg_vpu)
		edptx_regs_pr(edp, port, DPTC_REG_TYPE_VPU, debug_info_reg->reg_vpu);

	if (debug_info_reg->reg_analog_phy)
		edptx_regs_pr(edp, port, DPTC_REG_TYPE_PHY, debug_info_reg->reg_analog_phy);

	if (debug_info_reg->reg_dptx_IP) {
		edptx_regs_pr(edp, 0, DPTC_REG_TYPE_DP_IP, debug_info_reg->reg_dptx_IP);
		if (edp->sink.port_mask == 0x3)
			edptx_regs_pr(edp, 1, DPTC_REG_TYPE_DP_IP, debug_info_reg->reg_dptx_IP);
	}

	if (edp->status & eDPTX_STA_LINK_ON) {
		edptx_regs_pr(edp, port,
			DPTC_REG_TYPE_DPCD_RECEIVER_CAP, dptx_reg_DPCD_receiver_cap);
		edptx_regs_pr(edp, port,
			DPTC_REG_TYPE_DPCD_LINK_CONFIG, dptx_reg_DPCD_link_config);
		edptx_regs_pr(edp, port,
			DPTC_REG_TYPE_DPCD_LINK_STATUS, dptx_reg_DPCD_link_status);
	}
}

void edptx_debug_reset(struct edptx_drv_s *edp, uint8_t port_mask, uint8_t reset_part)
{
	uint8_t port;

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		edptx_if_path_reset(edp, port, reset_part);
	}
}
