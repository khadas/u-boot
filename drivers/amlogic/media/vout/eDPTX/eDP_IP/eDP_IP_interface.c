// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <amlogic/media/vout/eDPTX/eDPTX.h>
#include "eDP_IP_ctrls.h"
#include "../eDP_common.h"

struct edptx_if_ctrl_s *edptx_if_ctrl;

uint8_t edptx_if_aux_write(struct edptx_drv_s *edp, uint8_t port,
				uint32_t addr, int len, uint8_t *buf)
{
	if (edptx_if_ctrl->aux_write)
		return edptx_if_ctrl->aux_write(edp, port, addr, len, buf);
	return 0;
}

uint8_t edptx_if_aux_write_single(struct edptx_drv_s *edp, uint8_t port, uint32_t addr, uint8_t val)
{
	if (edptx_if_ctrl->aux_write_single)
		return edptx_if_ctrl->aux_write_single(edp, port, addr, val);
	return 0;
}

uint8_t edptx_if_aux_read(struct edptx_drv_s *edp, uint8_t port,
			uint32_t addr, int len, uint8_t *buf)
{
	if (edptx_if_ctrl->aux_read)
		return edptx_if_ctrl->aux_read(edp, port, addr, len, buf);
	return 0;
}

uint8_t edptx_if_aux_i2c_op(struct edptx_drv_s *edp, uint8_t port,
				uint8_t cmd_type, uint32_t dev_addr, uint8_t len, uint8_t *data)
{
	if (edptx_if_ctrl->aux_i2c_op)
		return edptx_if_ctrl->aux_i2c_op(edp, port, cmd_type, dev_addr, len, data);
	return 0;
}

void edptx_if_transmit_pattern(struct edptx_drv_s *edp, uint8_t port, uint8_t pattern, uint8_t lane,
			uint32_t cos_80b_0, uint32_t cos_80b_1, uint32_t cos_80b_2)
{
	if (edptx_if_ctrl->transmit_pattern)
		edptx_if_ctrl->transmit_pattern
			(edp, port, pattern, lane, cos_80b_0, cos_80b_1, cos_80b_2);
}

void edptx_if_set_MSA(struct edptx_drv_s *edp, uint8_t port)
{
	if (edptx_if_ctrl->set_MSA)
		edptx_if_ctrl->set_MSA(edp, port);
}

void edptx_if_path_reset(struct edptx_drv_s *edp, uint8_t port, uint8_t mask)
{
	if (edptx_if_ctrl->path_reset)
		edptx_if_ctrl->path_reset(edp, port, mask);
}

void edptx_if_set_lane_cfg(struct edptx_drv_s *edp, uint8_t port)
{
	if (edptx_if_ctrl->lane_cfg_to_IP)
		edptx_if_ctrl->lane_cfg_to_IP(edp, port);
}

void edptx_if_set_phy_cfg(struct edptx_drv_s *edp, uint8_t port, uint8_t lane_mask)
{
	if (edptx_if_ctrl->phy_cfg_to_IP)
		edptx_if_ctrl->phy_cfg_to_IP(edp, port, lane_mask);
}

void edptx_if_transmitter_init(struct edptx_drv_s *edp, uint8_t port)
{
	if (edptx_if_ctrl->transmitter_init)
		edptx_if_ctrl->transmitter_init(edp, port);
}

void edptx_if_transmitter_output(struct edptx_drv_s *edp, uint8_t port, uint8_t en)
{
	if (edptx_if_ctrl->transmitter_output)
		edptx_if_ctrl->transmitter_output(edp, port, en);
}

uint8_t edptx_if_get_hpd_level(struct edptx_drv_s *edp, uint8_t port)
{
	if (edptx_if_ctrl->get_hpd_level)
		return edptx_if_ctrl->get_hpd_level(edp, port);
	return 0;
}

uint16_t edptx_if_get_hpd_irq(struct edptx_drv_s *edp, uint8_t port)
{
	if (edptx_if_ctrl->get_hpd_irq)
		return edptx_if_ctrl->get_hpd_irq(edp, port);
	return 0;
}

void edptx_if_set_hpd_interrupt_mask(struct edptx_drv_s *edp, uint8_t port, uint8_t mask)
{
	if (edptx_if_ctrl->set_hpd_interrupt_mask)
		edptx_if_ctrl->set_hpd_interrupt_mask(edp, port, mask);
}

void edptx_if_scramble_reset_set(struct edptx_drv_s *edp, uint8_t port, uint8_t sr_type)
{
	if (edptx_if_ctrl->scramble_reset_set)
		edptx_if_ctrl->scramble_reset_set(edp, port, sr_type);
}

void edptx_if_PSR1_ctrl(struct edptx_drv_s *edp, uint8_t port, uint8_t flag)
{
	if (edptx_if_ctrl->PSR1_SDP_ctrl)
		edptx_if_ctrl->PSR1_SDP_ctrl(edp, port, flag);
}

void edptx_if_PSR2_ctrl(struct edptx_drv_s *edp, uint8_t port, uint8_t flag)
{
	if (edptx_if_ctrl->PSR2_SDP_en)
		edptx_if_ctrl->PSR2_SDP_en(edp, port, flag);
}

void edptx_if_reg_store(struct edptx_drv_s *edp, uint8_t port, uint32_t d0, uint32_t d1)
{
	if (edptx_if_ctrl->reg_store)
		edptx_if_ctrl->reg_store(edp, port, d0, d1);
}

void edptx_if_reg_store_get(struct edptx_drv_s *edp, uint8_t port, uint32_t *d0, uint32_t *d1)
{
	if (edptx_if_ctrl->reg_store_get)
		edptx_if_ctrl->reg_store_get(edp, port, d0, d1);
}

void edptx_if_IP_probe(struct edptx_drv_s *edp)
{
	switch (edp->data->chip_type) {
#if defined(CONFIG_MESON_T7) || defined(CONFIG_MESON_T7C)
	case eDPTX_CHIP_T7:
		edptx_if_ctrl = edptx_if_bind_t7(edp);
		break;
#endif
#if defined(CONFIG_MESON_A9)
	case eDPTX_CHIP_A9:
		if (1)
			edptx_if_ctrl = edptx_if_bind_tr14(edp);
		else
			edptx_if_ctrl = edptx_if_bind_third_party_API(edp);
		break;
#endif
	default:
		edptx_if_ctrl = NULL;
		eDP_ERR(edp, "%s: invalid chip type", __func__);
		return;
	}
}
