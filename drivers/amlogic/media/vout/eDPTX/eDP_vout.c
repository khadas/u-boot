// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

// #include <common.h>
#include <malloc.h>
#include <amlogic/cpu_id.h>
#include <fdtdec.h>
#ifdef CONFIG_SECURE_POWER_CONTROL
#include <asm/amlogic/arch/pwr_ctrl.h>
#endif
#include <string.h>
#include <amlogic/pm.h>
#include <amlogic/media/vout/eDPTX/eDPTX.h>
#include <amlogic/media/vout/eDPTX/eDPTX_export.h>
#include "eDP_common.h"
#include "eDP_dummy_reg.h"
#include <env.h>
#include <dm.h>

uint8_t edptx_print_level = 0xff;
static uint8_t edptx_debug_test_flag;

struct edptx_drv_s *edp_drivers[eDPTX_MAX_DRV];

// static char *g_dt_addr = (char *)gd->fdt_blob;

#if defined(CONFIG_MESON_T7) || defined(CONFIG_MESON_T7C)
// char *dptx_pm_name[eDPTX_MAX_DRV] = {"eDPTX-T7-0-pm", "eDPTX-T7-1-pm"};

static struct edptx_chip_data_s edptx_data_t7_0 = {
	.chip_type = eDPTX_CHIP_T7,
	.chip_name = "T7",
	.drv_max = 2,
	.offset_venc      = 0x0,
	.offset_venc_if   = 0x0,
	.offset_venc_data = 0x0,
	.venc_clk_msr_id  = 222,,

	.link_rate    = {DP_LINK_RATE_HBR, DP_LINK_RATE_HBR},
	.lane_count   = {4, 4},
	.TPS_support  = BIT(0),
	.pixel_clk_limit = 667,
};

static struct edptx_chip_data_s edptx_data_t7_1 = {
	.chip_type = eDPTX_CHIP_T7,
	.chip_name = "T7",
	.drv_max = 2,
	.offset_venc      = (0x600 << 2),
	.offset_venc_if   = (0x500 << 2),
	.offset_venc_data = (0x100 << 2),
	.venc_clk_msr_id  = 221,

	.link_rate    = {DP_LINK_RATE_HBR, 0},
	.lane_count   = {4, 0},
	.TPS_support  = BIT(0),
	.pixel_clk_limit = 667,
};

#elif defined(CONFIG_MESON_A9)
// char *dptx_pm_name[eDPTX_MAX_DRV] = {"eDPTX-A9-0-pm"};

static const struct edptx_chip_data_s edptx_data_a9_edp = {
	.chip_type = eDPTX_CHIP_A9,
	.chip_name = "A9",
	.offset_venc      = 0x0,
	.offset_venc_if   = 0x0,
	.offset_venc_data = 0x0,
	.venc_clk_msr_id  = 53,

	.link_rate    = {DP_LINK_RATE_HBR2},
	.lane_count   = {4},
	.TPS_support  = BIT(0) | BIT(1),
	.pixel_clk_limit = 667,
};

static const struct edptx_chip_data_s edptx_data_a9_dp = {
	.chip_type = eDPTX_CHIP_A9,
	.chip_name = "A9",
	.offset_venc      = 0x0,
	.offset_venc_if   = 0x0,
	.offset_venc_data = 0x0,
	.venc_clk_msr_id  = 53,

	.link_rate    = {DP_LINK_RATE_HBR2},
	.lane_count   = {1},
	.TPS_support  = BIT(0) | BIT(1),
	.pixel_clk_limit = 667,
};
#endif

static int edptx_chip_data_add(struct edptx_drv_s *edp)
{
#if defined(CONFIG_MESON_T7) || defined(CONFIG_MESON_T7C)
	if (edp->idx == 0)
		edp->data = (struct edptx_chip_data_s *)&edptx_data_t7_0;
	else
		edp->data = (struct edptx_chip_data_s *)&edptx_data_t7_1;
#elif defined(CONFIG_MESON_A9)
	if (edp->idx == 0)
		edp->data = (struct edptx_chip_data_s *)&edptx_data_a9_edp;
	else
		edp->data = (struct edptx_chip_data_s *)&edptx_data_a9_dp;
#else
	edp->data = NULL;
	eDP_ERR(edp, "chip or index invalid");
	return -1;
#endif

	eDP_PR(edp, "Chip: %u-%s, %u.%uGHz",
		edp->data->chip_type, edp->data->chip_name,
		(edp->data->link_rate[0] * 27) / 100,
		(edp->data->link_rate[0] * 27) % 100);
	return 0;
}

static int edptx_board_data_add(char *dt_addr, struct edptx_drv_s *edp)
{
	int parent_offset;
	char *propdata, snode[20];
	uint8_t i;

	sprintf(snode, "/eDPTX%u", edp->idx);
	parent_offset = fdt_path_offset(dt_addr, snode);
	if (parent_offset < 0) {
		eDP_ERR(edp, "load %s node: %s", snode, fdt_strerror(parent_offset));
		return -1;
	}

	eDP_DBG(edp, "load %s node", snode);

	/* check lcd status enable or not */
	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "status", NULL);
	if (!propdata) {
		eDP_ERR(edp, "failed to get status, default disable");
		return -1;
	}
	if (strcmp(propdata, "okay")) {
		eDP_PR(edp, "status disabled, exit");
		return -1;
	}

	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "device_name", NULL);
	if (propdata && (strlen(propdata) != 0)) {
		strncpy(edp->setting.dev_name, propdata, 31);
		eDP_PR(edp, "device name: %s", edp->setting.dev_name);
	} else {
		strcpy(edp->setting.dev_name, "Amlogic eDPTX");
	}

	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "edptx_vcc-gpio-name", NULL);
	if (propdata && (strlen(propdata) != 0)) {
		strncpy(edp->board_data.edptx_vcc_gpio_name, propdata, (eDPTX_GPIO_NAME_MAX - 1));
		eDP_PR(edp, "vcc GPIO: %s", edp->board_data.edptx_vcc_gpio_name);
	} else {
		strcpy(edp->board_data.edptx_vcc_gpio_name, "invalid");
	}

	/*
	 *propdata = (char *)fdt_getprop(dt_addr, parent_offset, "edptx_bl_en-gpio-name", NULL);
	 *if (propdata && (strlen(propdata) != 0)) {
	 *	strncpy(edp->board_data.edptx_bl_en_gpio_name, propdata, (eDPTX_GPIO_NAME_MAX - 1));
	 *	eDP_PR(edp, "bl en GPIO: %s", edp->board_data.edptx_bl_en_gpio_name);
	 *} else {
	 *	strcpy(edp->board_data.edptx_bl_en_gpio_name, "invalid");
	 *}
	 *propdata = (char *)fdt_getprop(dt_addr, parent_offset, "edptx_bl_pwm-gpio-name", NULL);
	 *if (propdata && (strlen(propdata) != 0)) {
	 *	strncpy(edp->board_data.edptx_bl_pwm_gpio_name, propdata, (eDPTX_GPIO_NAME_MAX - 1));
	 *	eDP_PR(edp, "bl pwm GPIO: %s", edp->board_data.edptx_bl_pwm_gpio_name);
	 *} else {
	 *	strcpy(edp->board_data.edptx_bl_pwm_gpio_name, "invalid");
	 *}
	 */

	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "drive-strength-lut", NULL);
	if (propdata) {
		for (i = 0; i < 30; i++) {
			edp->board_data.driver_strength_lut[i / 10][i % 3] =
				(u16)be32_to_cpup(((u32 *)propdata) + i);
		}
	} else {
		eDP_ERR(edp, "DPCD level to PHY LUT not set");
	}
	return 0;
}

// static int edptx_panel_data_add(struct edptx_drv_s *edp, struct display_config_s *config_p)
// {
// 	if (!config_p)
// 		return -1;

// 	if (config_p->sig.eDP.port_count) {
// 		eDP_PR(edp, "assign to %u port", config_p->sig.eDP.port_count);
// 		if (config_p->sig.eDP.port_count == 2)
// 			edp->sink.port_mask = 0x3;
// 		else if (config_p->sig.eDP.port_count == 4)
// 			edp->sink.port_mask = 0xf;
// 		else
// 			edp->sink.port_mask = 0x1;
// 	} else {
// 		edp->sink.port_mask = 0x1;
// 	}

// 	if (!config_p->sig.eDP.link_from_DPCD) {
// 		eDP_PR(edp, "assign to %u lane %u.%uG", config_p->sig.eDP.lane_count,
// 			config_p->sig.eDP.link_rate * 27 / 100,
// 			config_p->sig.eDP.link_rate * 27 % 100);
// 	} else {
// 		config_p->sig.eDP.link_rate = 0;
// 		config_p->sig.eDP.lane_count = 0;
// 	}

// 	if (config_p->sig.eDP.hpd_ignore)
// 		eDP_PR(edp, "assign to wait hpd %ums", config_p->sig.eDP.hpd_ignore);

// 	if (config_p->sig.eDP.training_mode)
// 		eDP_PR(edp, "assign training mode %u", config_p->sig.eDP.training_mode);

// 	edp->sink.config = config_p;

// 	return 0;
// }


static struct edptx_drv_s *edptx_driver_check_valid(uint8_t index)
{
	if (index >= eDPTX_MAX_DRV)
		return NULL;

	if (!edp_drivers[index] || !(edp_drivers[index]->status & eDPTX_STA_PROBE_DONE)) {
		eDPPR(0, LOG_E, "invalid eDP%d config", index);
		return NULL;
	}
	return edp_drivers[index];
}

static char *get_current_env_connector(unsigned char cnt_idx)
{
	char cnt_name[20];

	sprintf(cnt_name, "connector%hu_type", cnt_idx);

	return env_get(cnt_name);
}

int edptx_connector_check(struct edptx_drv_s *edp)
{
	char dptx_cnt_name[8];
	uint8_t i;
	char *cnt_type_name;

	sprintf(dptx_cnt_name, "EDP-%c", 'A' + edp->idx);
	for (i = 0; i < 3; i++) {
		cnt_type_name = get_current_env_connector(i);
		if (!cnt_type_name)
			continue;

		if (strcmp(dptx_cnt_name, cnt_type_name))
			continue;

		edp->viu_sel = i + 1;
		eDP_PR(edp, "%s: connector[%hu] - (%s)\n", __func__, i, cnt_type_name);
		return 0;
	}

	eDP_ERR(edp, "%s: no connector to eDPTX: %s", __func__, dptx_cnt_name);
	return -1;
}

int edptx_outputmode_check(struct edptx_drv_s *edp, char *mode)
{
	char vmd_name[24];
	uint8_t i;

	for (i = 0; i < eDPTX_DRV_VMODE_MAX; i++) {
		if (!(edp->vmode_mgr.vmodes[i].flag & VMODE_FLAG_VALID))
			continue;
		memset(vmd_name, 0, 24 * sizeof(char));
		__str_add_vmode(edp, vmd_name, i, 1);
		// printf("%s\n", vmd_name);
		if (strcmp(mode, vmd_name)) {
			edp->vmode_mgr.vmode_sel_idx = i;
			eDP_PR(edp, "%s: timing: %u, %s", __func__, i, mode);
			return 0;
		}
	}

	edp->vmode_mgr.vmode_sel_idx = U8_MAX;
	eDP_PR(edp, "%s: timing: %s (not match)", __func__, mode);
	return 0;
}

static void edptx_update_outputmode(struct edptx_drv_s *edp)
{
	char cnt_type_str[16] = "connectorX_type";
	char mode_env_name[16] = "outputmode\0\0";
	char temp_str[20] = "EDP-X";
	uint8_t i;

	if (!(edp->status & eDPTX_STA_LINK_ON)) {
		eDP_ERR(edp, "curr link not on");
		edp->vmode_mgr.vmode_sel_idx = U8_MAX;
	}

	temp_str[4] = 'A' + edp->idx;

	for (i = 0; i < eDPTX_MAX_VOUT; i++) {
		cnt_type_str[9] = '0' + i;
		if (env_get(cnt_type_str) && strcmp(temp_str, env_get(cnt_type_str)) == 0) {
			edp->viu_sel = 1 + i;
			if (i)
				mode_env_name[11] = '1' + i;
			break;
		}
	}
	if (!edp->viu_sel)
		return;

	memset(temp_str, 0, 20 * sizeof(char));
	__str_add_vmode(edp, temp_str, edp->vmode_mgr.vmode_sel_idx, 1);

	env_set(mode_env_name, temp_str);

	eDP_PR(edp, "%s=%s: set %s=%s",
		cnt_type_str, (char *)env_get(cnt_type_str), mode_env_name, temp_str);
}

/***** DISPLAYPORT DRIVER PREPARE / ENABLE / REMOVE ********/
static uint8_t edptx_module_prepare(struct edptx_drv_s *edp, char *mode)
{
	if ((edp->status & eDPTX_STA_PROBE_DONE) == 0)
		return 0;

	if ((edp->status & eDPTX_STA_DRV_READY) == 0)
		edptx_driver_ready(edp);

	return 0; // RGB
	/*
	edptx_drv_check_HPD(edp);

	if (edp->status & eDPTX_STA_HPD_HIGH)
		edptx_drv_start(edp);

	edptx_update_outputmode(edp);

	if (edp->status & eDPTX_STA_LINK_ON) {
		switch (edp->vmode_mgr.vmode_cfmt_sel) {
		case eDPTX_CFMT_YCbCr422_8bit:
		case eDPTX_CFMT_YCbCr422_10bit:
		case eDPTX_CFMT_YCbCr422_12bit:
		case eDPTX_CFMT_YCbCr444_8bit:
		case eDPTX_CFMT_YCbCr444_10bit:
		case eDPTX_CFMT_YCbCr444_12bit:
		case eDPTX_CFMT_YCbCr420_8bit:
		case eDPTX_CFMT_YCbCr420_10bit:
		case eDPTX_CFMT_YCbCr420_12bit:
		case eDPTX_CFMT_Y_only_8bit:
		case eDPTX_CFMT_Y_only_10bit:
		case eDPTX_CFMT_Y_only_12bit:
			return 2; // YUV
		case eDPTX_CFMT_RGB_6bit:
		case eDPTX_CFMT_RGB_8bit:
		case eDPTX_CFMT_RGB_10bit:
		case eDPTX_CFMT_RGB_12bit:
		default:
			return 0; // RGB
		}
	}
	return 0;
	*/
}

static uint8_t edptx_module_enable(struct edptx_drv_s *edp, char *mode)
{
	if ((edp->status & eDPTX_STA_PROBE_DONE) == 0)
		return 0;

	if ((edp->status & eDPTX_STA_DRV_READY) == 0)
		edptx_driver_ready(edp);

	edptx_drv_check_HPD(edp);

	if (edp->status & eDPTX_STA_HPD_HIGH)
		edptx_drv_start(edp);

	edptx_update_outputmode(edp);

	if (edp->status & eDPTX_STA_LINK_ON) {
		edptx_drv_disp_on(edp);

		switch (edp->vmode_mgr.vmode_cfmt_sel) {
		case eDPTX_CFMT_YCbCr422_8bit:
		case eDPTX_CFMT_YCbCr422_10bit:
		case eDPTX_CFMT_YCbCr422_12bit:
		case eDPTX_CFMT_YCbCr444_8bit:
		case eDPTX_CFMT_YCbCr444_10bit:
		case eDPTX_CFMT_YCbCr444_12bit:
		case eDPTX_CFMT_YCbCr420_8bit:
		case eDPTX_CFMT_YCbCr420_10bit:
		case eDPTX_CFMT_YCbCr420_12bit:
		case eDPTX_CFMT_Y_only_8bit:
		case eDPTX_CFMT_Y_only_10bit:
		case eDPTX_CFMT_Y_only_12bit:
			return 2; // YUV
		case eDPTX_CFMT_RGB_6bit:
		case eDPTX_CFMT_RGB_8bit:
		case eDPTX_CFMT_RGB_10bit:
		case eDPTX_CFMT_RGB_12bit:
		default:
			return 0; // RGB
		}
	}
	return 0;
}

static void dptx_module_disable(struct edptx_drv_s *edp)
{
	if (edp->status & eDPTX_STA_DISP_ON)
		edptx_drv_disp_off(edp);

	if (edp->status & eDPTX_STA_LINK_ON)
		edptx_driver_close(edp);
	//lcd_update_outputmode(pdrv);
}

/***** DISPLAYPORT DRIVER PREPARE / ENABLE / REMOVE END  ********/

/***** DISPLAYPORT DRIVER PROBE & REMOVE ********/
static struct edptx_drv_s *edptx_driver_add(uint8_t index, struct udevice *dev)
{
	struct edptx_drv_s *edp;
	// int init_once = 0;

	if (index >= eDPTX_MAX_DRV) {
		eDPPR(0, LOG_E, "%s: invalid index: %d\n", __func__, index);
		return NULL;
	}

	if (!edp_drivers[index]) {
		edp_drivers[index] = (struct edptx_drv_s *)malloc(sizeof(struct edptx_drv_s));
		if (!edp_drivers[index]) {
			eDPPR(index, LOG_E, "%s: Not enough memory", __func__);
			return NULL;
		}
		// init_once = 1;
	}

	edp = edp_drivers[index];
	memset(edp, 0, sizeof(struct edptx_drv_s));
	edp->idx = index;
	edp->dev = dev;
	// if (init_once) {
		//edp->power_on_suspend = 1;
		//edp->dev_pm_ops = dev_register_pm(lcd_pm_name[index],
		//	 &edp_drivers_suspend, &edp_drivers_resume, &edptx_driver_poweroff);
	// }

	/* default config */
	return edp;
}

static uint8_t edptx_panel_config_load_timing(char *dt_addr,
				int parent_offset, struct edptx_drv_s *edp)
{
	char snode[24];
	unsigned char i, j;
	unsigned int tmp;
	int lenp;
	char *propdata;

	for (i = 0; i < DPTX_DRV_TIMING_MAX; i++) {
		memset(snode, 0, 24 * sizeof(char));
		sprintf(snode, "timing-%u", i);
		propdata = (char *)fdt_getprop(dt_addr, parent_offset, snode, NULL);
		if (!propdata)
			break;

		edp->sink.panel_data.timing[i].h_period = (u16)be32_to_cpup(((u32 *)propdata) + 0);
		edp->sink.panel_data.timing[i].h_act    = (u16)be32_to_cpup(((u32 *)propdata) + 1);
		edp->sink.panel_data.timing[i].h_pw     = (u16)be32_to_cpup(((u32 *)propdata) + 2);
		edp->sink.panel_data.timing[i].h_bp     = (u16)be32_to_cpup(((u32 *)propdata) + 3);
		edp->sink.panel_data.timing[i].ctrl    |= (u16)be32_to_cpup(((u32 *)propdata) + 4) ?
							CTRL_HSYNC_POS : 0;
		edp->sink.panel_data.timing[i].v_period = (u16)be32_to_cpup(((u32 *)propdata) + 5);
		edp->sink.panel_data.timing[i].v_act    = (u16)be32_to_cpup(((u32 *)propdata) + 6);
		edp->sink.panel_data.timing[i].v_pw     = (u16)be32_to_cpup(((u32 *)propdata) + 7);
		edp->sink.panel_data.timing[i].v_bp     = (u16)be32_to_cpup(((u32 *)propdata) + 8);
		edp->sink.panel_data.timing[i].ctrl    |= (u16)be32_to_cpup(((u32 *)propdata) + 9) ?
							CTRL_VSYNC_POS : 0;
		edp->sink.panel_data.timing[i].h_blank  =
			edp->sink.panel_data.timing[i].h_period - edp->sink.panel_data.timing[i].h_act;
		edp->sink.panel_data.timing[i].v_blank  =
			edp->sink.panel_data.timing[i].v_period - edp->sink.panel_data.timing[i].v_act;
		edp->sink.panel_data.timing[i].h_fp = edp->sink.panel_data.timing[i].h_blank -
			(edp->sink.panel_data.timing[i].h_pw + edp->sink.panel_data.timing[i].h_bp);
		edp->sink.panel_data.timing[i].v_fp = edp->sink.panel_data.timing[i].v_blank -
			(edp->sink.panel_data.timing[i].v_pw + edp->sink.panel_data.timing[i].v_bp);

		tmp = (u16)be32_to_cpup(((u32 *)propdata) + 10);
		if (tmp == 30)
			edp->sink.panel_data.timing[i].cfmt = eDPTX_CFMT_RGB_10bit;
		else if (tmp == 18)
			edp->sink.panel_data.timing[i].cfmt = eDPTX_CFMT_RGB_6bit;
		else if (tmp == 12)
			edp->sink.panel_data.timing[i].cfmt = eDPTX_CFMT_Y_only_12bit;
		else if (tmp == 10)
			edp->sink.panel_data.timing[i].cfmt = eDPTX_CFMT_Y_only_10bit;
		else if (tmp == 8)
			edp->sink.panel_data.timing[i].cfmt = eDPTX_CFMT_Y_only_8bit;
		else
			edp->sink.panel_data.timing[i].cfmt = eDPTX_CFMT_RGB_8bit;

		tmp = (u16)be32_to_cpup(((u32 *)propdata) + 11);
		edp->sink.panel_data.timing[i].fr1000 =  tmp * 1000L;

		tmp = edp->sink.panel_data.timing[i].v_period * edp->sink.panel_data.timing[i].h_period * tmp;
		edp->sink.panel_data.timing[i].pclk = tmp;

		eDP_PR(edp, "Panel Config add Timing[%u]: %ux%u@%uhz", i,
			edp->sink.panel_data.timing[i].h_act, edp->sink.panel_data.timing[i].v_act,
			edp->sink.panel_data.timing[i].fr1000 / 1000);
		edp->sink.panel_data.timing_cnt++;

		memset(snode, 0, 24 * sizeof(char));
		sprintf(snode, "timing-%u-fr", i);
		propdata = (char *)fdt_getprop(dt_addr, parent_offset, snode, &lenp);
		if (propdata) {
			// eDP_PR(edp, "lenp=%d", lenp);
			for (j = 0; j < (lenp / sizeof(u32)); j++) {
				if (edp->sink.panel_data.timing[i].vmode_add_fr[j] == 0) {
					edp->sink.panel_data.timing[i].vmode_add_fr[j] =
						(u16)be32_to_cpup(((u32 *)propdata) + j);
					eDP_DBG(edp, "Panel Config Timing[%u] add fr[%u]=%u",
						i, j, edp->sink.panel_data.timing[i].vmode_add_fr[j]);
					break;
				}
			}
		}
		memset(snode, 0, 24 * sizeof(char));
		sprintf(snode, "timing-%u-range", i);
		propdata = (char *)fdt_getprop(dt_addr, parent_offset, snode, NULL);
		if (propdata) {
			edp->sink.panel_data.timing[i].frame_rate_range[0] =
				(u16)be32_to_cpup(((u32 *)propdata) + 0);
			edp->sink.panel_data.timing[i].frame_rate_range[1] =
				(u16)be32_to_cpup(((u32 *)propdata) + 1);
			eDP_DBG(edp, "Panel Config Timing[%u] range=[%u~%u]", i,
				edp->sink.panel_data.timing[i].frame_rate_range[0],
				edp->sink.panel_data.timing[i].frame_rate_range[1]);
		}

		memset(snode, 0, 24 * sizeof(char));
		sprintf(snode, "timing-%u-range-limit", i);
		propdata = (char *)fdt_getprop(dt_addr, parent_offset, snode, &lenp);
		if (propdata) {
			// eDP_PR(edp, "lenp=%d", lenp);
			edp->sink.panel_data.timing[i].v_period_range[0] =
				(u16)be32_to_cpup(((u32 *)propdata) + 2);
			edp->sink.panel_data.timing[i].v_period_range[1] =
				(u16)be32_to_cpup(((u32 *)propdata) + 3);
			edp->sink.panel_data.timing[i].pclk_range[0] =
				(u16)be32_to_cpup(((u32 *)propdata) + 4);
			edp->sink.panel_data.timing[i].pclk_range[1] =
				(u16)be32_to_cpup(((u32 *)propdata) + 5);
			eDP_DBG(edp, "Panel Config Timing[%u] limit vl=[%u~%u] pclk=[%u~%u]", i,
				edp->sink.panel_data.timing[i].v_period_range[0],
				edp->sink.panel_data.timing[i].v_period_range[1],
				edp->sink.panel_data.timing[i].pclk_range[0],
				edp->sink.panel_data.timing[i].pclk_range[1]);
		}
	}
	return i;
}

static uint8_t edptx_panel_data_add(char *dt_addr, struct edptx_drv_s *edp)
{
#ifdef CONFIG_OF_LIBFDT
	int parent_offset;
	char *propdata;
	uint8_t i;
	char *panel_type, str[15],  propname[30];

	if (edp->idx == 0)
		sprintf(str, "panel_type");
	else
		sprintf(str, "panel%d_type", edp->idx);
	panel_type = env_get(str);
	if (!panel_type) {
		eDP_PR(edp, "no %s exist", str);
		return 1;
	}

	snprintf(propname, 30, "/Panel_Groups/%s", panel_type);
	parent_offset = fdt_path_offset(dt_addr, propname);
	if (parent_offset < 0) {
		eDP_PR(edp, "%s: not find %s node: %s",
			__func__, propname, fdt_strerror(parent_offset));
		return 1;
	}

	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "HPD-ignore", NULL);
	if (propdata) {
		edp->setting.user_hpd_ignore = (u16)be32_to_cpup((u32 *)propdata);
		if (edp->setting.user_hpd_ignore)
			eDP_PR(edp, "HPD ignore: %ums", edp->setting.user_hpd_ignore);
	}

	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "assigned-link-rate", NULL);
	if (propdata) {
		edp->setting.user_link_rate = (u16)be32_to_cpup((u32 *)propdata);
		if (edp->setting.user_link_rate)
			eDP_PR(edp, "assigned link rate: %u", edp->setting.user_link_rate);
	} else {
		edp->setting.user_link_rate = 0;
	}

	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "assigned-lane-count", NULL);
	if (propdata) {
		edp->setting.user_lane_count = (u16)be32_to_cpup((u32 *)propdata);
		if (edp->setting.user_lane_count)
			eDP_PR(edp, "assigned lane count: %u", edp->setting.user_lane_count);
	} else {
		edp->setting.user_lane_count = 0;
	}

	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "assigned-port-count", NULL);
	if (propdata) {
		i = (u16)be32_to_cpup((u32 *)propdata);
		if (i == 4)
			edp->sink.port_mask = 0xf;
		else if (i == 2)
			edp->sink.port_mask = 0x3;
		else
			edp->sink.port_mask = 0x1;
		if (i)
			eDP_PR(edp, "assigned port mask: %u", edp->setting.user_port_mask);
	} else {
		edp->sink.port_mask = 0x1;
	}

	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "assigned-vmode", NULL);
	if (propdata) {
		edp->setting.user_vmode_sel = (u16)be32_to_cpup((u32 *)propdata);
		if (edp->setting.user_vmode_sel)
			eDP_PR(edp, "assigned vmode idx: %u", edp->setting.user_vmode_sel);
	} else {
		edp->setting.user_vmode_sel = 0;
	}

	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "assigned-disable-PSR", NULL);
	if (propdata) {
		edp->setting.user_disable_PSR = (u16)be32_to_cpup((u32 *)propdata);
		if (edp->setting.user_disable_PSR)
			eDP_PR(edp, "assigned disable PSR: %u", edp->setting.user_disable_PSR);
	} else {
		edp->setting.user_disable_PSR = 0;
	}

	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "assigned-preset-timing", NULL);
	if (propdata) {
		edp->setting.user_disable_PSR = (u16)be32_to_cpup((u32 *)propdata);
		if (edp->setting.user_disable_PSR)
			eDP_PR(edp, "assigned preset timing: %u", edp->setting.user_disable_PSR);
	} else {
		edp->setting.user_disable_PSR = 0;
	}

	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "assigned-preset-timing", NULL);
	if (propdata) {
		edp->setting.user_disable_PSR = (u16)be32_to_cpup((u32 *)propdata);
		if (edp->setting.user_disable_PSR)
			eDP_PR(edp, "assigned preset timing: %u", edp->setting.user_disable_PSR);
	} else {
		edp->setting.user_disable_PSR = 0;
	}
	edptx_panel_config_load_timing(dt_addr, parent_offset, edp);

	return 0;
#endif
	return 1;
}

static uint8_t edptx_config_load_from_dts(struct edptx_drv_s *edp)
{
#ifdef CONFIG_OF_LIBFDT
	int ret;

	char *dt_addr = (char *)gd->fdt_blob;

	ret = edptx_board_data_add(dt_addr, edp);
	if (ret) {
		eDP_PR(edp, "not loading board config");
		return 0;
	}

	ret = edptx_panel_data_add(dt_addr, edp);
	if (ret) {
		eDP_PR(edp, "not loading panel config");
		edp->setting.user_link_rate = 0;
		edp->setting.user_lane_count = 0;
		edp->sink.port_mask = 0x1;
		edp->setting.user_vmode_sel = 0;
		edp->setting.user_disable_PSR = 0;
		edp->setting.user_color_format = 0xff;
	}
#endif
	return 0;
}

static void edptx_user_env_load(struct edptx_drv_s *edp)
{
	char env_str[20];
	uint32_t temp;
	char *_str;

	sprintf(env_str, "edp%u_link_rate", edp->idx);
	temp = env_get_ulong(env_str, 10, 0);
	if (temp) {
		edp->setting.user_link_rate = temp;
		eDP_PR(edp, "user env: %s: %u", env_str, temp);
	}

	sprintf(env_str, "edp%u_lane_count", edp->idx);
	temp = env_get_ulong(env_str, 10, 0);
	if (temp) {
		edp->setting.user_lane_count = temp;
		eDP_PR(edp, "user env %s: %u", env_str, temp);
	}

	sprintf(env_str, "edp%u_hpd_ignore", edp->idx);
	temp = env_get_ulong(env_str, 10, 0);
	if (temp) {
		edp->setting.user_hpd_ignore = temp;
		eDP_PR(edp, "user env: %s: %u", env_str, temp);
	}

	sprintf(env_str, "edp%u_vmode", edp->idx);
	temp = env_get_ulong(env_str, 10, 0);
	if (temp) {
		edp->setting.user_vmode_sel = temp;
		eDP_PR(edp, "user env: %s: %u", env_str, temp);
	}

	sprintf(env_str, "edp%u_port_count", edp->idx);
	temp = env_get_ulong(env_str, 10, 0);
	if (temp) {
		if (temp == 4)
			edp->setting.user_port_mask = 0xf;
		else if (temp == 2)
			edp->setting.user_port_mask = 0x3;
		else
			edp->setting.user_port_mask = 0x1;
		eDP_PR(edp, "user env: %s: %u", env_str, temp);
		edp->sink.port_mask = edp->setting.user_port_mask;
	} else {
		edp->setting.user_port_mask = 0x1;
	}

	sprintf(env_str, "edp%u_psr_disable", edp->idx);
	temp = env_get_ulong(env_str, 10, 0);
	if (temp) {
		edp->setting.user_disable_PSR = 1;
		eDP_PR(edp, "user env: %s: %u", env_str, temp);
	}

	sprintf(env_str, "edp%u_color_format", edp->idx);
	_str = env_get(env_str);
	if (_str) {
		for (temp = 0;; temp++) {
			if (edptx_cfmt_table[temp].cfmt_id == eDPTX_CFMT_invalid)
				break;
			if (strcmp(_str, edptx_cfmt_table[temp].name) == 0) {
				edp->setting.user_color_format = temp;
				eDP_PR(edp, "user env: %s: %s", env_str, _str);
				break;
			}
		}
	}
}

static int edptx_driver_remove(uint8_t index)
{
	// if (index >= edp_drivers[index]->data->drv_max)
	// 	return 0;

	if (!edp_drivers[index])
		return 0;

	if (edp_drivers[index]->dev_pm_ops)
		dev_unregister_pm(edp_drivers[index]->dev_pm_ops);

	free(edp_drivers[index]);
	edp_drivers[index] = NULL;

	return 0;
}

static void edptx_power_domain_off(struct edptx_drv_s *edp)
{
#ifdef CONFIG_SECURE_POWER_CONTROL
	switch (edp->data->chip_type) {
#if defined(CONFIG_MESON_T7) || defined(CONFIG_MESON_T7C)
	case eDPTX_CHIP_T7:
		pwr_ctrl_psci_smc(PM_EDP0, 0);
		pwr_ctrl_psci_smc(PM_EDP1, 0);
		break;
#endif
#if defined(CONFIG_MESON_A9)
	case eDPTX_CHIP_A9:
		// pwr_ctrl_psci_smc(PM_EDP0, 0);
		break;
#endif
	default:
		return;
	}
	if (edptx_print_level >= LOG_I)
		eDP_PR(edp, "power domain off");
#endif
}

static void edptx_update_ctrl_bootargs(void)
{
	uint32_t val2 = 0, i, temp;
	char env_str[24];
	char ctrl_str[64];

	val2 |= edptx_print_level & 0x3;

	for (i = 0; i < eDPTX_MAX_DRV; i++) {
		sprintf(env_str, "edp%u_hpd_ignore", i);
		val2 |= env_get_ulong(env_str, 10, 0) ? (1 << (28 + i)) : 0;
	}

	for (i = 0; i < eDPTX_MAX_DRV; i++) {
		sprintf(env_str, "edp%u_port_count", i);
		if (env_get_ulong(env_str, 10, 0) == 4)
			temp = 3;
		else if (env_get_ulong(env_str, 10, 0) == 2)
			temp = 2;
		else if (env_get_ulong(env_str, 10, 0) == 1)
			temp = 1;
		else
			temp = 0;
		val2 |= temp << (20 + 2 * i);
	}

	sprintf(ctrl_str, "0x%x,%s,%s", val2, (char *)env_get("panel_type"), (char *)env_get("panel1_type"));
	env_set("eDP_ctrl", ctrl_str);
}

void edptx_global_init_once(void)
{
	if (edptx_print_level != 0xff)
		return;

	edptx_print_level = env_get_ulong("edptx_debug", 16, 1);
	eDPPR(0, LOG_I, "eDPTX print level: %u", edptx_print_level);

	edptx_debug_test_flag = env_get_ulong("edptx_test", 10, 0);
}


// int edptx_probe(void)
static int edptx_probe(struct udevice *dev)
{
	uint8_t i;
	int ret;
	uint32_t index = 0;
	struct edptx_drv_s *edp;

	edptx_global_init_once();

	ret = dev_read_u32(dev, "index", &index);
	if (ret) {
		eDPPR(0, LOG_I, "no index exist, default to 0");
		index = 0;
	}

	edp = edptx_driver_add(index, dev);
	if (!edp)
		return -1;

	edptx_chip_data_add(edp);
	edptx_phy_probe(edp);
	edptx_venc_probe(edp);
	edptx_clk_config_probe(edp);
	edptx_if_IP_probe(edp);
	ret = edptx_config_load_from_dts(edp);
	if (ret) {
		edptx_driver_remove(i);
		return -1;
	}
	edptx_user_env_load(edp);

	edp->status = eDPTX_STA_PROBE_DONE;

	edptx_power_domain_off(edp);

	edptx_update_ctrl_bootargs();
	return 0;
}

int edptx_remove(void)
{
	uint8_t i;

	// if (!dptx_dev_data)
	// 	return 0;

	for (i = 0; i < eDPTX_MAX_DRV; i++)
		edptx_driver_remove(i);

	return 0;
}

// void edptx_driver_probe(void)
// {
// 	edptx_probe();
// }
struct edptx_drv_s *aml_edptx_get_driver(uint8_t index)
{
	struct edptx_drv_s *edp = NULL;

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return NULL;

	return edp;
}

uint8_t edptx_driver_prepare(uint8_t index, char *mode)
{
	struct edptx_drv_s *edp;
	uint8_t port;

	if (!mode) {
		eDPPR(index, LOG_E, "%s: mode is NULL", __func__);
		return 0;
	}

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return 0;

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (edp->sink.port_mask & BIT(port)) {
			memset(&edp->sink.link[port], 0, sizeof(struct edptx_link_cfg_s));
		} else {
			if (!(edp->sink.port_mask & BIT(port)))
				continue;
			// free(edp->sink.link[port]);
			// edp->sink.link[port] = NULL;
			eDP_PR(edp, "clean unused link[%d]", port);
		}
	}

	// edp->sink.hpd_mask   = 0x1;
	if (edp->status & eDPTX_STA_DRV_READY) {
		eDP_PR(edp, "already prepared");
		return 0;
	}

	return edptx_module_prepare(edp, mode);
}

uint8_t edptx_driver_enable(uint8_t index, char *mode)
{
	struct edptx_drv_s *edp;
	uint8_t port;

	if (!mode) {
		eDPPR(index, LOG_E, "%s: mode is NULL", __func__);
		return 0;
	}

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return 0;

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (edp->sink.port_mask & BIT(port)) {
			// edp->sink.link[port] = malloc(sizeof(struct edptx_link_cfg_s));
			// if (!(edp->sink.port_mask & BIT(port))) {
			// 	eDP_ERR(edp, "link[%d] malloc failed", port);
			// 	continue;
			// }
			memset(&edp->sink.link[port], 0, sizeof(struct edptx_link_cfg_s));
		} else {
			if (!(edp->sink.port_mask & BIT(port)))
				continue;
			// free(edp->sink.link[port]);
			// edp->sink.link[port] = NULL;
			eDP_PR(edp, "clean unused link[%d]", port);
		}
	}

	if (edp->status & eDPTX_STA_DISP_ON) {
		eDP_PR(edp, "already enabled");
		return 0;
	}

	return edptx_module_enable(edp, mode);
}

void edptx_driver_disable(uint8_t index)
{
	struct edptx_drv_s *edp;
	uint8_t port;

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return;

	if ((edp->status & eDPTX_STA_LINK_ON) == 0) {
		eDP_PR(edp, "already disabled");
		return;
	}

	dptx_module_disable(edp);

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		// if (edp->sink.link[port])
		// 	free(edp->sink.link[port]);
		// edp->sink.link[port] = NULL;
	}
}

void edptx_driver_info(uint8_t index)
{
	struct edptx_drv_s *edp;

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return;

	edptx_info_print(edp);
}

void edptx_driver_reg_print(uint8_t index)
{
	struct edptx_drv_s *edp;

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return;

	edptx_reg_print(edp);
}

void edptx_driver_test(uint8_t index, uint8_t num)
{
	struct edptx_drv_s *edp;

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return;

	edptx_debug_test(edp, num);
}

unsigned int edptx_driver_outputmode_check(uint8_t index, char *mode)
{
	struct edptx_drv_s *edp;

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return 0;

	// dptx_connector_mode_check(edp, mode);

	return 0;
}

void edptx_driver_list_vmode(uint8_t index)
{
	struct edptx_drv_s *edp;

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return;

	edptx_list_support_vmode(edp);
}

void edptx_driver_set_vmode(uint8_t index, uint8_t num)
{
	struct edptx_drv_s *edp;

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return;

	edptx_user_set_vmode(edp, num);
}

void edptx_driver_reset(uint8_t index, uint8_t num)
{
	struct edptx_drv_s *edp;

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return;

	edptx_debug_reset(edp, 0xf, num);
}

void edptx_driver_PSR1_en(uint8_t index, uint8_t num)
{
	struct edptx_drv_s *edp;

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return;

	edptx_drv_eDP_PSR1_en(edp, 0xf, num);
}

void edptx_driver_PSR2_en(uint8_t index, uint8_t num)
{
	struct edptx_drv_s *edp;

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return;

	edptx_drv_eDP_PSR2_en(edp, 0xf, num);
}

void edptx_driver_set_pattern(uint8_t index, uint8_t pattern, uint32_t d0, uint32_t d1, uint32_t d2)
{
	struct edptx_drv_s *edp;

	edp = edptx_driver_check_valid(index);
	if (!edp)
		return;

	edptx_set_pattern_to_all_port(edp, pattern, d0, d1, d2);
}

void edptx_driver_set_link(uint8_t index, uint8_t lane, uint8_t rate)
{
	struct edptx_drv_s *edp;
	uint8_t port;

	edp = edptx_driver_check_valid(0);
	if (!edp)
		return;

	for (port = 0; port < eDPTX_MAX_PORT; port++) {
		if (!(edp->sink.port_mask & BIT(port)))
			continue;

		edp->sink.link[port].link_rate  = rate;
		edp->sink.link[port].lane_count = lane;

		edptx_clk_set_link_clk(edp, port, rate);
		edptx_set_lane_config(edp, port);
	}
}

static const struct udevice_id edptx_match_table[] = {
#if defined(CONFIG_MESON_A9)
	{
		.compatible = "amlogic, eDPTX-A9",
		.data = (long)&edptx_data_a9_edp,
	},
	{
		.compatible = "amlogic, eDPTX-A9-dp",
		.data = (long)&edptx_data_a9_dp,
	},
#endif
	{}
};

U_BOOT_DRIVER(edptx) = {
	.name = "edptx",
	.id = UCLASS_MISC,
	.of_match = of_match_ptr(edptx_match_table),
	.probe = edptx_probe,
	// .priv_auto = sizeof(struct aml_lcd_data_s),
};

