// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

// #include <common.h>
#include <malloc.h>
#include <amlogic/media/vout/eDPTX/eDPTX.h>
#include "../eDP_common.h"
#include "./eDP_clk_ctrl.h"
#include <linux/delay.h>

struct edptx_clk_op_s *dptx_clk_op;

void edptx_clk_set_vid_clk(struct edptx_drv_s *edp, uint32_t pixel_clk)
{
	uint8_t cnt = 0;

	if (dptx_clk_op->vid_clk_config)
		dptx_clk_op->vid_clk_config(edp, pixel_clk);
	if (dptx_clk_op->vid_clk_set)
		dptx_clk_op->vid_clk_set(edp);

	mdelay(1);

	while (dptx_clk_msr_check(edp->data->venc_clk_msr_id, pixel_clk)) {
		if (cnt++ >= 10) {
			eDP_ERR(edp, "%s timeout", __func__);
			break;
		}
	}
}

void dptx_clk_disable_vid_clk(struct edptx_drv_s *edp)
{
	if (dptx_clk_op->vid_clk_disable)
		dptx_clk_op->vid_clk_disable(edp);
}

void edptx_clk_set_link_clk(struct edptx_drv_s *edp, uint8_t port, uint8_t dptx_link_rate)
{
	if (dptx_clk_op->link_clk_config)
		dptx_clk_op->link_clk_config(edp, port, dptx_link_rate);

	if (dptx_clk_op->clktree_set)
		dptx_clk_op->clktree_set(edp);

	if (dptx_clk_op->link_clk_set)
		dptx_clk_op->link_clk_set(edp, port);

	if (dptx_clk_op->clk_ssc_switch)
		dptx_clk_op->clk_ssc_switch(edp, port, 1);
}

void dptx_clk_disable_link_clk(struct edptx_drv_s *edp, uint8_t port)
{
	if (dptx_clk_op->link_clk_disable)
		dptx_clk_op->link_clk_disable(edp, port);
}

void edptx_clk_config_print(struct edptx_drv_s *edp)
{
	if (dptx_clk_op->clk_config_print)
		dptx_clk_op->clk_config_print(edp);
}

void edptx_clk_config_probe(struct edptx_drv_s *edp)
{
	switch (edp->data->chip_type) {
#if defined(CONFIG_MESON_T7) || defined(CONFIG_MESON_T7C)
	case eDPTX_CHIP_T7:
		dptx_clk_op = edptx_clk_op_init_t7(edp);
		break;
#endif
#if defined(CONFIG_MESON_A9)
	case eDPTX_CHIP_A9:
		dptx_clk_op = edptx_clk_op_init_a9(edp);
		break;
#endif
	default:
		eDP_ERR(edp, "%s: invalid chip type", __func__);
		return;
	}
}
