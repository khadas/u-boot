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
	struct edptx_phy_cfg_s *phy = &edp->phy_cfg;

	edp_ana_write(ANACTRL_DIF_PHY_CNTL1, status ? 0x46770038 : 0);
	edp_ana_write(ANACTRL_DIF_PHY_CNTL2, status ? 0x0000ffff : 0);
	edp_ana_write(ANACTRL_DIF_PHY_CNTL3,
		status ? (0x16530028 | (phy->lane[0].preem << 28)) : 0);
	edp_ana_write(ANACTRL_DIF_PHY_CNTL4,
		status ? (0x16530028 | (phy->lane[1].preem << 28)) : 0);
	edp_ana_write(ANACTRL_DIF_PHY_CNTL5,
		status ? (0x16530028 | (phy->lane[2].preem << 28)) : 0);
	edp_ana_write(ANACTRL_DIF_PHY_CNTL6,
		status ? (0x16530028 | (phy->lane[3].preem << 28)) : 0);
	// edp_ana_write(ANACTRL_DIF_PHY_CNTL7, data_lane);
	// edp_ana_write(ANACTRL_DIF_PHY_CNTL8, data_lane);
	// edp_ana_write(ANACTRL_DIF_PHY_CNTL9, data_lane);
}

static void dptx1_ana_phy_cntl_set(struct edptx_drv_s *edp, uint8_t status)
{
	struct edptx_phy_cfg_s *phy = &edp->phy_cfg;

	edp_ana_write(ANACTRL_DIF_PHY_CNTL10, status ? 0x46770038 : 0);
	edp_ana_write(ANACTRL_DIF_PHY_CNTL11, status ? 0x0000ffff : 0);

	edp_ana_write(ANACTRL_DIF_PHY_CNTL12,
		status ? (0x16530028 | (phy->lane[0].preem << 28)) : 0);
	edp_ana_write(ANACTRL_DIF_PHY_CNTL13,
		status ? (0x16530028 | (phy->lane[1].preem << 28)) : 0);
	edp_ana_write(ANACTRL_DIF_PHY_CNTL14,
		status ? (0x16530028 | (phy->lane[2].preem << 28)) : 0);
	edp_ana_write(ANACTRL_DIF_PHY_CNTL15,
		status ? (0x16530028 | (phy->lane[3].preem << 28)) : 0);
	// edp_ana_write(ANACTRL_DIF_PHY_CNTL16, data_lane);
	// edp_ana_write(ANACTRL_DIF_PHY_CNTL17, data_lane);
	// edp_ana_write(ANACTRL_DIF_PHY_CNTL18, data_lane);
}

static void edptx_ana_phy_set(struct edptx_drv_s *edp, uint8_t port, u8 status)
{
	// uint32_t flag, data_lane0_aux, data_lane1_aux, data_lane;
	struct edptx_phy_cfg_s *phy = &edp->phy_cfg;
	uint32_t vswing;

	eDP_P_PR(edp, port, "%s: %u", __func__, status);

	if (edp->idx == 0) {
		if (port == 0)
			edptx0_ana_phy_cntl_set(edp, status);
		else if (port == 1)
			dptx1_ana_phy_cntl_set(edp, status);
	} else {
		dptx1_ana_phy_cntl_set(edp, status);
	}
	if (status) {
		vswing = phy->vswing >= 0x3 ? phy->vswing : 0x3;
		edp_ana_write(ANACTRL_DIF_PHY_CNTL19, 0x00406240 | vswing);
	}

	// eDP_PR(edp, "phy lane_lock: 0x%x\n", phy_ctrl_p->lane_lock);
}

static void edptx_phy_enable_t7(struct edptx_drv_s *edp, uint8_t port)
{
	edp->phy_cfg.vswing = 0x3; //enabled with a low vsw to make aux ok
	edptx_ana_phy_set(edp, port, 1);
	edptx_dphy_set(edp, port, 1);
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
	edptx_dphy_set(edp, port, 1);
}

static struct edptx_phy_ctrl_s dptx_phy_ctrl_t7 = {
	.lane_lock     = 0,
	.phy_enable    = edptx_phy_enable_t7,
	.phy_disable   = edptx_phy_disable_t7,
	.phy_set_lane  = edptx_phy_set_lane_t7,
};

struct edptx_phy_ctrl_s *dptx_phy_config_init_t7(void)
{
	return &dptx_phy_ctrl_t7;
}
