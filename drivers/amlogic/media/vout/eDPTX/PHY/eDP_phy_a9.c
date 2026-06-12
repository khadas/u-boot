// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

// #include <common.h>
#include <linux/types.h>
#include <amlogic/media/vout/eDPTX/eDPTX.h>
#include "eDP_phy_config.h"
#include "../eDP_common.h"
#include "../eDP_regs.h"

static void edptx_dphy_set(struct edptx_drv_s *edp, uint8_t port, u8 on_off)
{
	unsigned int reg_dphy_tx_ctrl0, reg_dphy_tx_ctrl1;
	unsigned int bit_data_in_lvds, bit_data_in_edp, bit_lane_sel;

	if (edp->idx == 0 && port == 0) {
		reg_dphy_tx_ctrl0 = COMBO_DPHY_EDP_LVDS_TX_PHY0_CNTL0;
		reg_dphy_tx_ctrl1 = COMBO_DPHY_EDP_LVDS_TX_PHY0_CNTL1;
		bit_data_in_lvds = 0;
		bit_data_in_edp = 1;
		bit_lane_sel = 0;
	} else if (edp->idx == 1 || (edp->idx == 0 && port == 1)) { //edp->idx == 1
		reg_dphy_tx_ctrl0 = COMBO_DPHY_EDP_LVDS_TX_PHY1_CNTL0;
		reg_dphy_tx_ctrl1 = COMBO_DPHY_EDP_LVDS_TX_PHY1_CNTL1;
		bit_data_in_lvds = 2;
		bit_data_in_edp = 3;
		bit_lane_sel = 16;
	} else {
		return;
	}

	if (on_off) {
		// sel dphy data_in
		edp_combo_dphy_setb(COMBO_DPHY_CNTL0, 0, bit_data_in_lvds, 1);
		edp_combo_dphy_setb(COMBO_DPHY_CNTL0, 1, bit_data_in_edp, 1);
		// sel dphy lane
		edp_combo_dphy_setb(COMBO_DPHY_CNTL1, 0x155, bit_lane_sel, 10);
		// sel edp fifo clkdiv 20, enable lane
		edp_combo_dphy_write(reg_dphy_tx_ctrl0, ((0x4 << 5) | (0x1f << 16)));
		edp_combo_dphy_setb(reg_dphy_tx_ctrl1, 1, 6, 10); // fifo enable
		edp_combo_dphy_setb(reg_dphy_tx_ctrl1, 1, 7, 10); // fifo wr enable

		edp_combo_dphy_write(reg_dphy_tx_ctrl1, 0x000000d1); // !temp
	} else {
		edp_combo_dphy_setb(reg_dphy_tx_ctrl1, 0, 7, 10); // fifo wr disable
		edp_combo_dphy_setb(reg_dphy_tx_ctrl1, 0, 6, 10); // fifo disable
		edp_combo_dphy_setb(reg_dphy_tx_ctrl0, 0, 16, 8); // lane disable
	}
}

static void edptx0_ana_phy_cntl_set(struct edptx_drv_s *edp, uint8_t status)
{
	uint8_t rst_clktree;

	rst_clktree = edp_ana_getb(ANACTRL_DIF_PHY_CNTL9, 25, 1);

	edp_ana_setb(ANACTRL_DIF_PHY_CNTL6, 0x0027, 0, 16);
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL7, 0x4fb0, 0, 16);
	// edp_ana_write(ANACTRL_DIF_PHY_CNTL8, 0x4026);
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL8, 0xc026, 0, 16);
	// edp_ana_write(ANACTRL_DIF_PHY_CNTL9, 0mwx03dde450);

	edp_ana_setb(ANACTRL_DIF_PHY_CNTL1, 0x3208, 0, 16);
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL2, 0x3208, 0, 16);
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL3, 0x3208, 0, 16);
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL4, 0x3208, 0, 16);
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL5, 0x3208, 0, 16);


	edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 0, 26, 1); //prbs_en
	if (!rst_clktree)
		edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 0, 25, 1); //clk tree reset_en
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 3, 18, 2); //a_mode set eDP
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 1, 16, 1); //a clktree en
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 1, 15, 1); //clk_tree ldo for clk
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 1, 14, 1); //clk tree ldo en for clk
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 0x4, 11, 3); //clktree ldo sel
	// edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 0x4, 8, 3); //dsi LP Vref
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 0, 7, 1); //bg vol sel:0:bg_vol,1:res div od advv18
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 1, 6, 1); //bg en
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 0, 5, 1); //bg en
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 0x10, 0, 5); //current trim mode
	edp_ana_setb(ANACTRL_DIF_PHY_CNTL9, 1, 25, 1); //data_en
}

static void edptx_ana_phy_set(struct edptx_drv_s *edp, uint8_t port, uint8_t status)
{
	// uint32_t flag, data_lane0_aux, data_lane1_aux, data_lane;
	// struct edptx_phy_cfg_s *phy = &edp->phy_cfg;
	// uint32_t vswing;

	eDP_P_PR(edp, port, "%s: %u", __func__, status);

	if (edp->idx == 0) {
		edptx0_ana_phy_cntl_set(edp, status);
	} else {
		//dptx1_ana_phy_cntl_set(edp, status);
	}
	// if (status) {
	// 	vswing = phy->vswing >= 0x3 ? phy->vswing : 0x3;
	// 	edp_ana_write(ANACTRL_DIF_PHY_CNTL19, 0x00406240 | vswing);
	// }

	// eDP_PR(edp, "phy lane_lock: 0x%x\n", phy_ctrl_p->lane_lock);
}

static void edptx_phy_enable_t7(struct edptx_drv_s *edp, uint8_t port)
{
	edp->phy_cfg.vswing = 0x3; //enabled with a low vsw to make aux ok
	edptx_ana_phy_set(edp, port, 1);
	// edptx_dphy_set(edp, port, 1);
}

static void edptx_phy_disable_t7(struct edptx_drv_s *edp, uint8_t port)
{
	edptx_dphy_set(edp, port, 0);
	edptx_ana_phy_set(edp, port, 0);
}

static void edptx_phy_set_lane_t7(struct edptx_drv_s *edp, uint8_t port, uint8_t lane_mask)
{
	// !!!!!!!!!!!!!!!!!!!
	edptx_ana_phy_set(edp, port, 1);
	// edptx_dphy_set(edp, port, 1);
}

static struct edptx_phy_ctrl_s dptx_phy_ctrl_a9 = {
	.lane_lock     = 0,
	.phy_enable    = edptx_phy_enable_t7,
	.phy_disable   = edptx_phy_disable_t7,
	.phy_set_lane  = edptx_phy_set_lane_t7,
};

struct edptx_phy_ctrl_s *dptx_phy_config_init_a9(void)
{
	return &dptx_phy_ctrl_a9;
}
