// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

// #include <common.h>
#include <amlogic/media/vout/eDPTX/eDPTX.h>
#include "eDP_phy_config.h"
#include "../eDP_common.h"

struct edptx_phy_ctrl_s *dptx_phy_ctrl;

void edptx_phy_enable(struct edptx_drv_s *edp, uint8_t port)
{
	if (!dptx_phy_ctrl->phy_enable) {
		eDP_P_PR(edp, port, "%s: phy_enable is null", __func__);
		return;
	}

	eDP_P_DBG(edp, port, "%s", __func__);
	dptx_phy_ctrl->phy_enable(edp, port);
}

void edptx_phy_disable(struct edptx_drv_s *edp, uint8_t port)
{
	if (!dptx_phy_ctrl->phy_disable) {
		eDP_P_PR(edp, port, "%s: phy_disable is null", __func__);
		return;
	}

	eDP_P_DBG(edp, port, "%s", __func__);
	dptx_phy_ctrl->phy_disable(edp, port);
}

void edptx_phy_set_lane(struct edptx_drv_s *edp, uint8_t port, uint8_t lane_mask)
{
	if (!dptx_phy_ctrl->phy_disable) {
		eDP_P_PR(edp, port, "%s: phy_disable is null", __func__);
		return;
	}

	eDP_P_DBG(edp, port, "%s", __func__);
	dptx_phy_ctrl->phy_set_lane(edp, port, lane_mask);
}

void edptx_phy_probe(struct edptx_drv_s *edp)
{
	switch (edp->data->chip_type) {
#if defined(CONFIG_MESON_T7) || defined(CONFIG_MESON_T7C)
	case eDPTX_CHIP_T7:
		dptx_phy_ctrl = dptx_phy_config_init_t7();
		break;
#endif
#if defined(CONFIG_MESON_A9)
	case eDPTX_CHIP_A9:
		dptx_phy_ctrl = dptx_phy_config_init_a9();
		break;
#endif
	default:
		break;
	}
}
