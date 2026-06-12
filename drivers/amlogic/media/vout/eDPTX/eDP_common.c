// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

// #include <common.h>
#include <malloc.h>
#include <dm.h>
#include <asm/gpio.h>
#include <asm/amlogic/arch/gpio.h>
#include <fdtdec.h>
#include <string.h>
#include <amlogic/media/vout/eDPTX/eDPTX.h>
#include <amlogic/media/vout/eDPTX/DPCD_REG.h>
#include "eDP_common.h"
#include <linux/delay.h>

#define VOUT_CONNECTOR_MAX 3

void dptx_act_timing_to_venc_config(struct edptx_drv_s *edp)
{
	unsigned short h_period, v_period, h_active, v_active;
	unsigned short hsync_bp, hsync_width, vsync_bp, vsync_width;
	unsigned short de_hstart, de_vstart;
	unsigned short hstart, hend, vstart, vend;
	// unsigned short h_delay = 0;

	edp->venc_cfg.ppc = 1;
	edp->venc_cfg.enc_clk = edp->act_timing.pclk / edp->venc_cfg.ppc;
	if (edp->venc_cfg.ppc > 1) {
		eDP_PR(edp, "%s: ppc=%d, pixel_clk=%d, enc_clk=%d\n",
		      __func__, edp->venc_cfg.ppc, edp->act_timing.pclk, edp->venc_cfg.enc_clk);
	}

	h_period    = edp->act_timing.h_period;
	v_period    = edp->act_timing.v_period;
	h_active    = edp->act_timing.h_act;
	v_active    = edp->act_timing.v_act;
	hsync_bp    = edp->act_timing.h_bp;
	hsync_width = edp->act_timing.h_pw;
	vsync_bp    = edp->act_timing.v_bp;
	vsync_width = edp->act_timing.v_pw;

	de_hstart = hsync_bp + hsync_width;
	de_vstart = vsync_bp + vsync_width;

	// edp->venc_cfg.hstart = de_hstart - h_delay;
	edp->venc_cfg.hstart = de_hstart;
	edp->venc_cfg.vstart = de_vstart;
	edp->venc_cfg.hend   = h_active + edp->venc_cfg.hstart - 1;
	edp->venc_cfg.vend   = v_active + edp->venc_cfg.vstart - 1;

	edp->venc_cfg.de_hs_addr = de_hstart;
	edp->venc_cfg.de_he_addr = de_hstart + h_active;
	edp->venc_cfg.de_vs_addr = de_vstart;
	edp->venc_cfg.de_ve_addr = de_vstart + v_active - 1;

	hstart = (de_hstart + h_period - hsync_bp - hsync_width) % h_period;
	hend   = (de_hstart + h_period - hsync_bp) % h_period;
	edp->venc_cfg.hs_hs_addr = hstart;
	edp->venc_cfg.hs_he_addr = hend;
	edp->venc_cfg.hs_vs_addr = 0;
	edp->venc_cfg.hs_ve_addr = v_period - 1;

	edp->venc_cfg.vs_hs_addr = (hstart + h_period) % h_period;
	edp->venc_cfg.vs_he_addr = edp->venc_cfg.vs_hs_addr;
	vstart = (de_vstart + v_period - vsync_bp - vsync_width) % v_period;
	vend   = (de_vstart + v_period - vsync_bp) % v_period;
	edp->venc_cfg.vs_vs_addr = vstart;
	edp->venc_cfg.vs_ve_addr = vend;

	eDP_DBG(edp,
		"hs_hs=%d hs_he=%d hs_vs=%d hs_ve=%d vs_hs=%d vs_he=%d vs_vs=%d vs_ve=%d",
		edp->venc_cfg.hs_hs_addr, edp->venc_cfg.hs_he_addr,
		edp->venc_cfg.hs_vs_addr, edp->venc_cfg.hs_ve_addr,
		edp->venc_cfg.vs_hs_addr, edp->venc_cfg.vs_he_addr,
		edp->venc_cfg.vs_vs_addr, edp->venc_cfg.vs_ve_addr);
}

void edptx_set_phy_config(struct edptx_drv_s *edp, uint8_t port, uint8_t use_preset)
{
	uint8_t i, data[4];

	for (i = 0; i < 4; i++)
		data[i] = use_preset ?
			edp->sink.link[port].preset_ds[i] : edp->sink.link[port].curr_ds[i];

	edptx_if_set_phy_cfg(edp, port, use_preset);

	edptx_phy_set_lane(edp, port, 0x1e);

	//write the preset values to the sink device
	data[0] = ds_to_DPCD_LANESET(data[0]);
	data[1] = ds_to_DPCD_LANESET(data[1]);
	data[2] = ds_to_DPCD_LANESET(data[2]);
	data[3] = ds_to_DPCD_LANESET(data[3]);
	if (edptx_if_aux_write(edp, port, DPCD_TRAINING_LANE0_SET, 4, data))
		eDP_P_ERR(edp, port, "DP sink set phy failed");
}

void edptx_set_lane_config(struct edptx_drv_s *edp, uint8_t port)
{
	unsigned char auxdata[2];

	eDP_P_PR(edp, port, "%d lane %u.%uGHz ss_en=%u, enhanced_frame=%d",
		edp->sink.link[port].lane_count,
		(edp->sink.link[port].link_rate * 27) / 100,
		(edp->sink.link[port].link_rate * 27) % 100,
		edp->sink.link[port].ssc_en,
		edp->sink.link[port].enh_frame_en);

	edptx_if_set_lane_cfg(edp, port);

	// sink Link-rate and Lane_count
	auxdata[0] = edp->sink.link[port].link_rate;  //DPCD_LINK_BANDWIDTH_SET
	//DPCD_LANE_COUNT_SET
	auxdata[1] = edp->sink.link[port].lane_count |
		     (edp->sink.link[port].enh_frame_en ? BIT(7) : 0);

	if (edptx_if_aux_write(edp, port, DPCD_LINK_BW_SET, 2, auxdata))
		eDP_P_ERR(edp, port, "sink set lane rate & count failed");

	auxdata[0] = edp->sink.link[port].ssc_en ? BIT(0) : 0;
	if (edptx_if_aux_write(edp, port, DPCD_DOWNSPREAD_CONTROL, 1, auxdata))
		eDP_P_ERR(edp, port, "sink set down-spread failed.");
}

/* ************************************************** *
 * vout server api
 * **************************************************
 */
void edptx_list_support_vmode(struct edptx_drv_s *edp)
{
	edptx_print_vmode(edp, 0xff);
}

void edptx_user_set_vmode(struct edptx_drv_s *edp, uint8_t vmd_idx)
{
	struct edptx_vmode_s *dp_vmode;
	uint8_t port;

	dp_vmode = edptx_get_vmode(edp, vmd_idx);
	if (!dp_vmode) {
		eDP_ERR(edp, "vmode[%u] not available", vmd_idx);
		return;
	}
	edptx_venc_enable(edp, 0);
	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		edptx_if_transmitter_output(edp, port, 0);
	}
	mdelay(10);

	edptx_vmode_apply_to_act_timing(edp, dp_vmode);
	edptx_act_timing_apply(edp);

	edptx_update_ctrl_store_args(edp);

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;

		edptx_if_set_MSA(edp, port);
		edptx_set_content_protection(edp, port);

		// edptx_if_path_reset(edp, port, DPTX_RESET_eDP_PIPE);
	}

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		edptx_if_transmitter_output(edp, port, 1);
	}
	// mdelay(10);
	edptx_venc_enable(edp, 1);
}

void edptx_eDP_PSR1(struct edptx_drv_s *edp, uint8_t port, uint8_t flag)
{
	uint8_t auxdata[4] = {0, 0, 0, 0};

	if (!(edp->sink.port_mask & BIT(port)))
		return;

	if (edptx_if_aux_write_single(edp, port,
				DPCD_eDP_PSR_ENABLE_AND_CONF, BIT(0) | BIT(1) | BIT(3)))
		eDP_P_ERR(edp, port, "DPCD SET PSR1 EN ERROR");

	edptx_if_PSR1_ctrl(edp, port, 1);

	// // error, should check vbp time
	udelay(edptx_PSR_setup_time[edp->sink.cap.eDP.PSR_setup_time] + 20);
	edptx_if_aux_write_single(edp, port, DPCD_eDP_PSR_ENABLE_AND_CONF, BIT(0) | BIT(3));

	edptx_if_aux_read(edp, port, DPCD_PSR_ERROR_STATUS, 4, auxdata);

	eDP_PR(edp, "%s finished 0x%x 0x%x 0x%x", __func__, auxdata[0], auxdata[1], auxdata[2]);
}

void edptx_eDP_PSR2(struct edptx_drv_s *edp, uint8_t port, uint8_t flag)
{
	uint8_t auxdata[4] = {0, 0, 0, 0};

	if (!(edp->sink.port_mask & BIT(port)))
		return;

	if (edptx_if_aux_write_single(edp, port,
					DPCD_eDP_PSR_ENABLE_AND_CONF, BIT(0) | BIT(1) | BIT(3)))
		eDP_P_ERR(edp, port, "DPCD SET PSR2 EN ERROR");

	edptx_if_PSR1_ctrl(edp, port, 1);

	// // error, should check vbp time
	udelay(edptx_PSR_setup_time[edp->sink.cap.eDP.PSR_setup_time] + 20);
	mdelay(100);
	//edptx_if_aux_write_single(edp, port, DPCD_eDP_PSR_ENABLE_AND_CONF, BIT(0) | BIT(3));

	edptx_if_aux_read(edp, port, DPCD_PSR_ERROR_STATUS, 4, auxdata);

	eDP_PR(edp, "%s finished 0x%x 0x%x 0x%x\n", __func__, auxdata[0], auxdata[1], auxdata[2]);
}
