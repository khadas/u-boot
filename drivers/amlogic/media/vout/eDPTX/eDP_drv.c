// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <config.h>
#include <linux/kernel.h>
#ifdef CONFIG_SECURE_POWER_CONTROL
#include <asm/amlogic/arch/pwr_ctrl.h>
#endif
#include <amlogic/media/vout/eDPTX/eDPTX.h>
#include <amlogic/media/vout/eDPTX/DPCD_REG.h>
#include <amlogic/media/vout/backlight/aml_bl.h>
#include "eDP_regs.h"
#include "eDP_common.h"
#include <linux/delay.h>

#define DPTX_HPD_TIMEOUT        200
#define DPTX_DELAY_AFTER_HPD    200

static void edptx_power_init(struct edptx_drv_s *edp, uint8_t port, int flag)
{
#ifdef CONFIG_SECURE_POWER_CONTROL
	switch (edp->data->chip_type) {
#if defined(CONFIG_MESON_T7) || defined(CONFIG_MESON_T7C)
	case eDPTX_CHIP_T7:
		//#define PM_EDP0 48
		//#define PM_EDP1 49
		if (edp->idx == 0) {
			if (port == 0)
				pwr_ctrl_psci_smc(PM_EDP0, flag);
			else if (port == 1)
				pwr_ctrl_psci_smc(PM_EDP1, flag);
		} else {
			pwr_ctrl_psci_smc(PM_EDP1, flag);
		}
		break;
#endif
#if defined(CONFIG_MESON_A9)
	case eDPTX_CHIP_A9:
		//#define PM_EDP0 48
		//#define PM_EDP1 49
		// if (edp->idx == 0) {
		// 	if (port == 0)
		// 		pwr_ctrl_psci_smc(PM_EDP0, flag);
		// 	else if (port == 1)
		// 		pwr_ctrl_psci_smc(PM_EDP1, flag);
		// } else {
		// 	pwr_ctrl_psci_smc(PM_EDP1, flag);
		// }
		break;
#endif

	default:
		return;
	}
	eDP_P_DBG(edp, port, "power domain %s", flag ? "on" : "off");
#endif
}

void edptx_update_ctrl_store_args(struct edptx_drv_s *edp)
{
	uint32_t val0 = 0;

	val0 |= (edp->vmode_mgr.vmode_sel_idx & 0xff)  << 0;
	val0 |= (edp->vmode_mgr.vmode_cfmt_sel & 0xf)  << 8;
	val0 |= (edp->status & eDPTX_STA_DISP_ON) ? 1 << 12 : 0;
	val0 |= 1 << 15;
	// val0 = 0xffff;
	edptx_if_reg_store(edp, 0, val0, 0);

	val0 = 0;
	edptx_if_reg_store_get(edp, 0, &val0, NULL);
	eDP_PR(edp, "if_reg_store=0x%x", val0);
}

void edptx_driver_ready(struct edptx_drv_s *edp)
{
	uint8_t port;

	if (!(edp->status & (eDPTX_STA_PROBE_DONE))) {
		eDP_ERR(edp, "sta=0x%x, not ready for %s", edp->status, __func__);
		return;
	}

	eDP_PR(edp, "driver prepare(ver %s)", DPTX_DRV_VERSION);
	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		edptx_phy_enable(edp, port);
		edptx_power_init(edp, port, 1);
	}

	edptx_venc_enable(edp, 0);

	edptx_gpio_set(edp->board_data.edptx_vcc_gpio_name, 1); // gpio DP PWR
	// disp_mdelay(edp->sink.config->sig.eDP.power_delay);

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		edptx_if_transmitter_init(edp, port);
	}
	edptx_HPD_pinmux_set(edp);

	edp->status |= eDPTX_STA_DRV_READY;

}

void edptx_drv_check_HPD(struct edptx_drv_s *edp)
{
	uint16_t i = 0;
	uint8_t data;

	if (!(edp->status & (eDPTX_STA_PROBE_DONE | eDPTX_STA_DRV_READY))) {
		eDP_ERR(edp, "eDPTX sta=0x%x, not ready for %s", edp->status, __func__);
		return;
	}

	if (edp->sink.panel_data.eDP.hpd_ignore) {
		eDP_PR(edp, "ignore HPD[%ums]", edp->sink.panel_data.eDP.hpd_ignore);
		mdelay(edp->sink.panel_data.eDP.hpd_ignore);
		edp->status |= eDPTX_STA_HPD_HIGH;
		return;
	}

	while (i < DPTX_HPD_TIMEOUT) {
		data = edptx_if_get_hpd_level(edp, 0);
		if (data) {
			edp->status |= eDPTX_STA_HPD_HIGH;
			eDP_PR(edp, "HPD after %ums", i);
			return;
		}
		mdelay(1);
		i++;
	}

	// eDP_PR(edp, "DPTX HPD is LOW");
	// edp->status &= ~eDPTX_STA_HPD_HIGH;
	edp->status |= eDPTX_STA_HPD_HIGH;
}

static void dptx_config_timing_probe(struct edptx_drv_s *edp)
{
	eDP_DBG(edp, "%s ok", __func__);
}

void edptx_drv_start(struct edptx_drv_s *edp)
{
	struct edptx_vmode_s *dp_vmode = NULL;
	uint8_t port;
	// uint32_t val0 = 0;

	eDP_PR(edp, "driver start(ver %s)", DPTX_DRV_VERSION);

	if (!(edp->status & (eDPTX_STA_PROBE_DONE | eDPTX_STA_DRV_READY | eDPTX_STA_HPD_HIGH))) {
		eDP_ERR(edp, "eDPTX sta=0x%x, not ready for %s", edp->status, __func__);
		goto dptx_setup_link_fail;
	}

	mdelay(DPTX_DELAY_AFTER_HPD);

	edptx_venc_enable(edp, 0);
	// edptx_if_path_reset(edp, 0, DPTX_RESET_VENC);
	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		edptx_if_transmitter_init(edp, port);
		edptx_clk_set_link_clk(edp, port, DP_LINK_RATE_RBR);

		edptx_set_phy_config(edp, port, 1); // ?

		// Power up link
		if (edptx_if_aux_write_single(edp, port, DPCD_SET_POWER, 0x1))
			eDP_P_ERR(edp, port, "DPCD SET POWER ERROR");
		mdelay(20);

		// dptx_link_cfg_dft(edp, port);
		// DP protocol: EDID -> DPCD, Intel: DPCD -> EDID
		if (edptx_DPCD_capability_to_link_cfg(edp, port))
			eDP_P_ERR(edp, port, "DPCD capability detect ERROR");

		edptx_link_policy_maker(edp, port);
	}

#ifdef CONFIG_AML_BACKLIGHT
	aml_bl_config_add_post(edp->idx, 0, 0x10 & edp->idx);
#endif

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		edptx_set_lane_config(edp, port);
		edptx_set_phy_config(edp, port, 1); // ?
	}

	edptx_link_training(edp);

	if (edp->sink.panel_data.timing_cnt)
		dptx_config_timing_probe(edp);
	else
		__dptx_EDID_probe(edp);

	edptx_vmode_manage(edp);
	if (edp->setting.user_vmode_sel)
		dp_vmode = edptx_get_vmode(edp, edp->setting.user_vmode_sel);
	if (!dp_vmode)
		dp_vmode = edptx_get_optimum_vmode(edp);
	if (!dp_vmode) {
		dp_vmode = &DPTX_SafeMode_640x480_vmode;
		eDP_ERR(edp, "no vmode to satisfy BW, to safemode 480P");
	}
	edptx_vmode_apply_to_act_timing(edp, dp_vmode);
	edptx_act_timing_apply(edp);

	// edptx_if_aux_write_single(edp, 0, 0x108, 0x1);
	// edptx_if_aux_write_single(edp, 1, 0x108, 0x1);
	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		edptx_if_set_MSA(edp, port);
		edptx_set_content_protection(edp, port);
	}

	// edptx_mute_set(edp, 1);

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		edptx_if_transmitter_output(edp, port, 1);
	}

	edptx_update_ctrl_store_args(edp);

	edptx_venc_enable(edp, 1);
	mdelay(1);

	edp->status |= eDPTX_STA_LINK_ON;
	eDP_PR(edp, "enable main stream[0x%x] video finished", edp->sink.port_mask);
	return;

dptx_setup_link_fail:
	dp_vmode = &DPTX_SafeMode_640x480_vmode;
	edptx_vmode_apply_to_act_timing(edp, dp_vmode);
	edptx_act_timing_apply(edp);
	edptx_update_ctrl_store_args(edp);
}

void edptx_drv_disp_on(struct edptx_drv_s *edp)
{
	if (!(edp->status &
	      (eDPTX_STA_PROBE_DONE | eDPTX_STA_DRV_READY | eDPTX_STA_HPD_HIGH | eDPTX_STA_LINK_ON))) {
		eDP_ERR(edp, "eDPTX sta=0x%x, not ready for %s", edp->status, __func__);
		return;
	}

#ifdef CONFIG_AML_BACKLIGHT
	aml_bl_edp_on_ctrl(edp->idx);
#endif

	//temp, wait bl
	//edptx_gpio_set(edp->board_data.edptx_bl_en_gpio_name, 1);
	//edptx_gpio_set(edp->board_data.edptx_bl_pwm_gpio_name, 1);

	edp->status |= eDPTX_STA_DISP_ON;
}

void edptx_drv_disp_off(struct edptx_drv_s *edp)
{
	if (!(edp->status & (eDPTX_STA_PROBE_DONE | eDPTX_STA_DRV_READY))) {
		eDP_ERR(edp, "eDPTX sta=0x%x, not ready for %s", edp->status, __func__);
		return;
	}

	//temp, wait bl
	//edptx_gpio_set(edp->board_data.edptx_bl_en_gpio_name, 0);
	//edptx_gpio_set(edp->board_data.edptx_bl_pwm_gpio_name, 0);

#ifdef CONFIG_AML_BACKLIGHT
	aml_bl_edp_off_ctrl(edp->idx);
#endif
	mdelay(5);
	edptx_mute_set(edp, 1);
	mdelay(20);

	edp->status &= ~eDPTX_STA_DISP_ON;
}

void edptx_driver_close(struct edptx_drv_s *edp)
{
	unsigned char auxdata;
	int ret;
	uint8_t port;

	if (!(edp->status & (eDPTX_STA_PROBE_DONE | eDPTX_STA_DRV_READY))) {
		eDP_ERR(edp, "sta=0x%x, not ready", edp->status);
		return;
	}

	if (!(edp->status & eDPTX_STA_LINK_ON)) {
		eDP_PR(edp, "%s done", __func__);
		return;
	}

	// dptx_clear_timing(edp);
	// Power down link
	auxdata = 0x5;
	// 010b = Set all link to D3 (power-down mode).
	// 101b = Set Main-Link D3, keep AUX block fully powered
	for (port = 3; port > 0; port--) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		ret = edptx_if_aux_write(edp, port, DPCD_SET_POWER, 1, &auxdata);
		if (ret)
			eDP_DBG(edp, "sink power down link failed");
	}
	eDP_PR(edp, "disable main stream video");
	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		edptx_if_transmitter_output(edp, port, 0);
		edptx_if_path_reset(edp, port, DPTX_RESET_ALL);

		// edptx_if_transmitter_output(edp, port, DPTX_IP_TRANSMITTER_OUTPUT_OFF);
		// edptx_if_path_reset(edp, port, DPTX_RESET_ALL);
		// dptx_clk_disable_link_clk(edp, port);
		// edptx_phy_disable(edp, port);
	}

	// eedptx_power_init(edp, 0, 0);

	edptx_gpio_set(edp->board_data.edptx_vcc_gpio_name, 0); // gpio eDP PWR
	// edp->vcc_off_at_ticks = xTaskGetTickCountFrom?ISR();

	edp->status &= ~eDPTX_STA_LINK_ON;
	eDP_PR(edp, "%s finished\n", __func__);
}

void edptx_drv_eDP_PSR1_en(struct edptx_drv_s *edp, uint8_t port_mask, uint8_t en)
{
	uint8_t port;

	if (!(edp->status &
	      (eDPTX_STA_PROBE_DONE | eDPTX_STA_DRV_READY | eDPTX_STA_HPD_HIGH | eDPTX_STA_LINK_ON))) {
		eDP_ERR(edp, "eDPTX sta=0x%x, not ready for %s", edp->status, __func__);
		return;
	}

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		edptx_eDP_PSR1(edp, port, en);
	}
}

void edptx_drv_eDP_PSR2_en(struct edptx_drv_s *edp, uint8_t port_mask, uint8_t en)
{
	uint8_t port;

	if (!(edp->status &
	      (eDPTX_STA_PROBE_DONE | eDPTX_STA_DRV_READY | eDPTX_STA_HPD_HIGH | eDPTX_STA_LINK_ON))) {
		eDP_ERR(edp, "eDPTX sta=0x%x, not ready for %s", edp->status, __func__);
		return;
	}

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;
		edptx_eDP_PSR2(edp, port, en);
	}
}
