// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <dm.h>
#include <asm/gpio.h>
#ifdef CONFIG_AML_LCD
#include <amlogic/media/vout/lcd/aml_lcd.h>
#endif
#ifdef CONFIG_AML_eDPTX
#include <amlogic/media/vout/eDPTX/eDPTX_export.h>
#endif
#include <amlogic/media/vout/panel_utils/panel_utils.h>
#include "lcd_bl.h"
#include "bl_reg.h"
#include <stdlib.h>
#include <pwm.h>
// #include "../lcd_common.h"

#define PWM_REG_MAX    0xffffffff

static char *bl_pwm_name[] = {
	"PWM_A",
	"PWM_B",
	"PWM_C",
	"PWM_D",
	"PWM_E",
	"PWM_F",
	"PWM_G",
	"PWM_H",
	"PWM_I",
	"PWM_J",
	"PWM_K",
	"PWM_L",
	"PWM_M",
	"PWM_N"
};

static char *bl_pwm_ao_name[] = {
	"PWM_AO_A",
	"PWM_AO_B",
	"PWM_AO_C",
	"PWM_AO_D",
	"PWM_AO_E",
	"PWM_AO_F",
	"PWM_AO_G",
	"PWM_AO_H"
};

static char bl_pwm_vs_name[] = {"PWM_VS"};
static char bl_pwm_invalid_name[] = {"invalid"};

enum bl_pwm_port_e bl_pwm_str_to_num(const char *str)
{
	enum bl_pwm_port_e pwm_port = BL_PWM_MAX;
	int i, end;

	end = ARRAY_SIZE(bl_pwm_name);

	for (i = 0; i < end; i++) {
		if (strcmp(str, bl_pwm_name[i]) == 0) {
			pwm_port = i + BL_PWM_A;
			return pwm_port;
		}
	}

	end = ARRAY_SIZE(bl_pwm_ao_name);

	for (i = 0; i < end; i++) {
		if (strcmp(str, bl_pwm_ao_name[i]) == 0) {
			pwm_port = i + BL_PWM_AO_A;
			return pwm_port;
		}
	}

	if (strcmp(str, bl_pwm_vs_name) == 0) {
		pwm_port = BL_PWM_VS;
		return pwm_port;
	}

	return BL_PWM_MAX;
}

char *bl_pwm_num_to_str(unsigned int num)
{
	unsigned int temp;

	if (num < BL_PWM_AO_A) {
		temp = num - BL_PWM_A;
		if (temp >= ARRAY_SIZE(bl_pwm_name))
			return bl_pwm_invalid_name;
		return bl_pwm_name[temp];
	} else if (num < BL_PWM_VS) {
		temp = num - BL_PWM_AO_A;
		if (temp >= ARRAY_SIZE(bl_pwm_ao_name))
			return bl_pwm_invalid_name;
		return bl_pwm_ao_name[temp];
	} else if (num == BL_PWM_VS) {
		return bl_pwm_vs_name;
	}

	return bl_pwm_invalid_name;
}

int bl_str_to_pwm_method(const char *str, int def_val)
{
	if (strcmp(str, "BL_PWM_NEGATIVE") == 0)
		return BL_PWM_NEGATIVE;
	else if (strcmp(str, "BL_PWM_POSITIVE") == 0)
		return BL_PWM_POSITIVE;
	else
		return def_val;
}

unsigned int bl_pwm_duty_input_scale(struct aml_bl_drv_s *bdrv, unsigned int duty)
{
	unsigned int out_duty, half;
	unsigned long long temp = BL_PWM_DUTY_FULL_SCALE;

	if (!bdrv || bdrv->config.pwm_duty_in_scale == 0)
		return 0;

	half = (bdrv->config.pwm_duty_in_scale + 1) >> 1;
	out_duty = lcd_do_div(duty * temp + half, bdrv->config.pwm_duty_in_scale);
	out_duty = (out_duty > BL_PWM_DUTY_FULL_SCALE) ? BL_PWM_DUTY_FULL_SCALE : out_duty;
	return out_duty;
}

unsigned int bl_pwm_duty_output_scale(struct aml_bl_drv_s *bdrv, unsigned int duty)
{
	unsigned int in_duty, half = (BL_PWM_DUTY_FULL_SCALE + 1) >> 1;
	unsigned long long temp;

	if (!bdrv || bdrv->config.pwm_duty_in_scale == 0)
		return 0;

	temp = bdrv->config.pwm_duty_in_scale;
	in_duty = lcd_do_div(duty * temp + half, BL_PWM_DUTY_FULL_SCALE);
	return in_duty;
}

void bl_pwm_curve_duty_init(struct bl_pwm_config_s *bl_pwm)
{
	struct pwm_curve_s *pwm_curve;
	unsigned int step_duty;

	if (!bl_pwm)
		return;

	pwm_curve = &bl_pwm->pwm_curve;
	step_duty = (bl_pwm->pwm_duty_max - bl_pwm->pwm_duty_min + 2) >> 2;

	pwm_curve->curve_duty[0] = bl_pwm->pwm_duty_min;
	pwm_curve->curve_duty[1] = pwm_curve->curve_duty[0] + step_duty;
	pwm_curve->curve_duty[2] = pwm_curve->curve_duty[1] + step_duty;
	pwm_curve->curve_duty[3] = pwm_curve->curve_duty[2] + step_duty;
	pwm_curve->curve_duty[4] = bl_pwm->pwm_duty_max;

	if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL) {
		BLPR("pwm curve duty: %d  %d  %d  %d  %d, tp:%d %d en:%d, step:%d\n",
		     pwm_curve->curve_duty[0], pwm_curve->curve_duty[1],
		     pwm_curve->curve_duty[2], pwm_curve->curve_duty[3],
		     pwm_curve->curve_duty[4], pwm_curve->turn_point_duty,
		     pwm_curve->turn_point_level, pwm_curve->en,
		     step_duty);
	}
}

void bl_pwm_curve_level_init(struct bl_pwm_config_s *bl_pwm)
{
	struct pwm_curve_s *pwm_curve;
	int step;

	if (!bl_pwm)
		return;

	pwm_curve = &bl_pwm->pwm_curve;
	step = (bl_pwm->bl_level_max - bl_pwm->bl_level_min + 2) >> 2;
	pwm_curve->step_level = step;
	pwm_curve->curve_level[0] = bl_pwm->bl_level_min;
	pwm_curve->curve_level[1] = pwm_curve->curve_level[0] + step;
	pwm_curve->curve_level[2] = pwm_curve->curve_level[1] + step;
	pwm_curve->curve_level[3] = pwm_curve->curve_level[2] + step;
	pwm_curve->curve_level[4] = bl_pwm->bl_level_max;

	pwm_curve->turn_point_duty = bl_pwm->bl_level_max;
	pwm_curve->turn_point_level = bl_pwm->bl_level_max;
	pwm_curve->en = 0;
}

static int bl_pwm_curve_to_pwm_duty(struct bl_pwm_config_s *bl_pwm, int level)
{
	struct pwm_curve_s *pwm_curve;
	int lmin, lmax, duty_out = 0;
	int l0, l1, l2, l3, l4, tp_level, step, delta;
	unsigned int d0, d1, d2, d3, d4, tp, en = 0;

	lmin = bl_pwm->bl_level_min;
	lmax = bl_pwm->bl_level_max;
	if (level < lmin || level > lmax || lmin >= lmax)
		return -1; //invalid

	pwm_curve = &bl_pwm->pwm_curve;
	d0 = pwm_curve->curve_duty[0];
	d1 = pwm_curve->curve_duty[1];
	d2 = pwm_curve->curve_duty[2];
	d3 = pwm_curve->curve_duty[3];
	d4 = pwm_curve->curve_duty[4];
	l0 = pwm_curve->curve_level[0];
	l1 = pwm_curve->curve_level[1];
	l2 = pwm_curve->curve_level[2];
	l3 = pwm_curve->curve_level[3];
	l4 = pwm_curve->curve_level[4];
	tp = pwm_curve->turn_point_duty;
	tp_level = pwm_curve->turn_point_level;
	step = pwm_curve->step_level;
	en = pwm_curve->en;//1:adim,2:pdim,3:linear

	switch (en) {
	case 1:
	case 2:
		if (d0 == d4) {
			duty_out = d0;
		} else if (tp == d0) {/*adim*/
			step = BL_PWM_DUTY_FULL_SCALE - tp_level;
			delta = (step + 1) >> 1;
			if (level <= tp_level)
				duty_out = d0;
			else
				duty_out =  ((level - tp_level) * (d4 - d0) + delta) / step + d0;
		} else if (tp == d4) {/*pdim*/
			step = tp_level;
			delta = (step + 1) >> 1;
			if (level >= tp_level)
				duty_out = d4;
			else
				duty_out = (level * (d4 - d0) + delta) / tp_level + d0;
		}
		break;
	default: //normal
		delta = (step + 1) >> 1;

		if (level <= l1)
			duty_out = ((d1 - d0) * (level - l0) + delta) / step + d0;
		else if (level <= l2)
			duty_out = ((d2 - d1) * (level - l1) + delta) / step + d1;
		else if (level <= l3)
			duty_out = ((d3 - d2) * (level - l2) + delta) / step + d2;
		else if (level <= l4)
			duty_out = ((d4 - d3) * (level - l3) + delta) / step + d3;
		break;
	}

	if (duty_out > d4)
		duty_out = d4;

	if (lcd_debug_print_flag & LCD_DBG_PR_BL_ADV)
		BLPR("pwm_curve: %d_%d %d_%d %d_%d %d_%d %d_%d, tp=%d_%d, lvl_i=%d, duty_o=%d, en=%d\n",
		     l0, d0, l1, d1, l2, d2, l3, d3, l4, d4, tp, tp_level, level, duty_out, en);

	return duty_out;
}

static int bl_level_to_pwm_duty(struct aml_bl_drv_s *bdrv,
				struct bl_pwm_config_s *bl_pwm, int level)
{
	int lmin, lmax, dmin, dmax;
	int half, duty;
	unsigned long long temp;

	lmin = bl_pwm->bl_level_min;
	lmax = bl_pwm->bl_level_max;
	if (level < lmin || level > lmax || lmin >= lmax)
		return -1; //invalid

	if (bdrv->config.pwm_mapping_method == PWM_MAP_NORMALIZATION) {
		dmin = 0;
		dmax = BL_PWM_DUTY_FULL_SCALE;
	} else { //PWM_MAP_RESCALING
		dmin = bl_pwm->pwm_duty_min;
		dmax = bl_pwm->pwm_duty_max;
	}
	if (dmin > dmax)
		return -1;
	half = (lmax - lmin + 1) >> 1;
	temp = dmax - dmin;
	duty = lcd_do_div(temp * (level - lmin) + half, lmax - lmin) + dmin;
	return duty;
}

static void bl_pwm_duty_to_pwm_value(struct bl_pwm_config_s *bl_pwm)
{
	unsigned int half = (BL_PWM_DUTY_FULL_SCALE + 1) >> 1;
	unsigned long long temp;

	temp = bl_pwm->pwm_cnt;
	bl_pwm->pwm_value = lcd_do_div(temp * bl_pwm->pwm_duty + half, BL_PWM_DUTY_FULL_SCALE);
}

static int bl_pwm_out_level_check(struct bl_pwm_config_s *bl_pwm)
{
	int out_level = 0xff;

	switch (bl_pwm->pwm_method) {
	case BL_PWM_POSITIVE:
		if (bl_pwm->pwm_duty == 0)
			out_level = 0;
		else if (bl_pwm->pwm_duty == BL_PWM_DUTY_FULL_SCALE)
			out_level = 1;
		else
			out_level = 0xff;
		break;
	case BL_PWM_NEGATIVE:
		if (bl_pwm->pwm_duty == 0)
			out_level = 1;
		else if (bl_pwm->pwm_duty == BL_PWM_DUTY_FULL_SCALE)
			out_level = 0;
		else
			out_level = 0xff;
		break;
	default:
		BLERR("%s: port %d: invalid pwm_method %d\n",
			__func__, bl_pwm->pwm_port, bl_pwm->pwm_method);
		break;
	}

	return out_level;
}

/*************************  common pwm control ******************** */
void bl_pwm_common_set_value(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm)
{
	int ret;

	ret = pwm_set_invert(bl_pwm->pwm_dev, 0, (bl_pwm->pwm_method == BL_PWM_NEGATIVE) ? 1 : 0);
	if (ret)
		BL_ERR(bdrv, "%s invert failed %d", __func__, ret);

	ret = pwm_set_config(bl_pwm->pwm_dev, 0, bl_pwm->pwm_cnt, bl_pwm->pwm_value);
	if (ret)
		BL_ERR(bdrv, "%s config failed %d", __func__, ret);
}

void bl_pwm_common_en(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm, int flag)
{
	int ret;

	if (!bl_pwm->pwm_dev)
		return;

	if (flag) {
		ret = pwm_set_invert(bl_pwm->pwm_dev, 0,
			(bl_pwm->pwm_method == BL_PWM_NEGATIVE) ? 1 : 0);
		if (ret)
			BL_ERR(bdrv, "%s invert failed %d", __func__, ret);

		ret = pwm_set_config(bl_pwm->pwm_dev, 0, bl_pwm->pwm_cnt, bl_pwm->pwm_value);
		if (ret)
			BL_ERR(bdrv, "%s config failed %d", __func__, ret);
		ret = pwm_set_enable(bl_pwm->pwm_dev, 0, 1);
		BL_DBG(bdrv, "%s enable %u/%u pol=%u", __func__, bl_pwm->pwm_value, bl_pwm->pwm_cnt,
			bl_pwm->pwm_method);
	} else {
		ret = pwm_set_enable(bl_pwm->pwm_dev, 0, 0);
	}

	if (ret)
		BL_ERR(bdrv, "%s enable failed %d", __func__, ret);
}

void bl_pwm_common_init(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm)
{
	struct ofnode_phandle_args args;
	struct udevice *pwm_dev;
	int ret = 0;

	if (bl_pwm->pwm_dev) {
		// ret = device_remove(bl_pwm->pwm_dev, DM_REMOVE_NORMAL);
		BL_PR(bdrv, "remove pwm_dev %d", ret);
		bl_pwm->pwm_dev = NULL;
	}

	ret = dev_read_phandle_with_args(bdrv->udev, "pwms", NULL, 0, 0, &args);
	if (ret)
		BL_PR(bdrv, "dt pwms failed: %d", ret);

	ret = uclass_get_device_by_ofnode(UCLASS_PWM, args.node, &pwm_dev);
	if (ret) {
		BL_PR(bdrv, "no pwm dev from ofnode %d", ret);
		bl_pwm->pwm_dev = NULL;
		return;
	}

	bl_pwm->pwm_dev = pwm_dev;
}
/*************************  common pwm control END ******************** */

/*************************  pwm vs control ******************** */

void bl_pwm_vs_reg_dump(void)
{
	BLPR("pwm_vs_reg0  = 0x%08x\n", lcd_vcbus_read(VPU_VPU_PWM_V0));
	BLPR("pwm_vs_reg1  = 0x%08x\n", lcd_vcbus_read(VPU_VPU_PWM_V1));
	BLPR("pwm_vs_reg2  = 0x%08x\n", lcd_vcbus_read(VPU_VPU_PWM_V2));
	BLPR("pwm_vs_reg3  = 0x%08x\n", lcd_vcbus_read(VPU_VPU_PWM_V3));
	// if (pwm_vs_flag) {
	if (1) {
		lcd_vcbus_setb(VPU_VPU_PWM_H0, 1, 31, 1);
		BLPR("pwm_vs_reg4  = 0x%08x\n", lcd_vcbus_read(VPU_VPU_PWM_V0));
		BLPR("pwm_vs_reg5  = 0x%08x\n", lcd_vcbus_read(VPU_VPU_PWM_V1));
		BLPR("pwm_vs_reg6  = 0x%08x\n", lcd_vcbus_read(VPU_VPU_PWM_V2));
		BLPR("pwm_vs_reg7  = 0x%08x\n", lcd_vcbus_read(VPU_VPU_PWM_V3));
		lcd_vcbus_setb(VPU_VPU_PWM_H0, 0, 31, 1);
	}
}

static void bl_pwm_vs_set_value(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm)
{
	unsigned int vs[8], ve[8], sw, n, i, pol = 0;
	unsigned int out_level = 0xff;

	pol = (bl_pwm->pwm_method == BL_PWM_NEGATIVE) ? 1 : 0;
	out_level = bl_pwm_out_level_check(bl_pwm);
	BL_DBG(bdrv, "%s: pwm_duty=%d, out_level=%d", __func__, bl_pwm->pwm_duty, out_level);

	if (out_level == 0) {
		for (i = 0; i < 8; i++) {
			vs[i] = 0x1fff;
			ve[i] = 0;
		}
	} else if (out_level == 1) {
		for (i = 0; i < 8; i++) {
			vs[i] = 0;
			ve[i] = 0x1fff;
		}
	} else {
		bl_pwm->pwm_hi = bl_pwm->pwm_value;
		n = bl_pwm->pwm_freq;
		sw = (bl_pwm->pwm_cnt * 10 / n + 5) / 10;
		bl_pwm->pwm_hi = (bl_pwm->pwm_hi * 10 / n + 5) / 10;
		bl_pwm->pwm_hi = (bl_pwm->pwm_hi > 1) ? bl_pwm->pwm_hi : 1;
		BL_DBG(bdrv, "n=%d, sw=%d, pwm_high=%d, phase=%d",
			n, sw, bl_pwm->pwm_hi, bl_pwm->pwm_phase);
		for (i = 0; i < n; i++) {
			vs[i] = 1 + (sw * i) + bl_pwm->pwm_phase;
			ve[i] = vs[i] + bl_pwm->pwm_hi - 1;
			BL_DBG(bdrv, "vs[%d]=%d, ve[%d]=%d", i, vs[i], i, ve[i]);
		}
		for (i = n; i < 8; i++) {
			vs[i] = 0x1fff;
			ve[i] = 0x1fff;
		}
	}
	lcd_vcbus_write(VPU_VPU_PWM_V0, (pol << 31) | (ve[0] << 16) | (vs[0]));
	lcd_vcbus_write(VPU_VPU_PWM_V1, (ve[1] << 16) | (vs[1]));
	lcd_vcbus_write(VPU_VPU_PWM_V2, (ve[2] << 16) | (vs[2]));
	lcd_vcbus_write(VPU_VPU_PWM_V3, (ve[3] << 16) | (vs[3]));
	// if (bl_pwm_ctrl_conf->pwm_vs_flag) {
	if (1) {
		BL_DBG(bdrv, "pwm_vs_flag support");
		lcd_vcbus_setb(VPU_VPU_PWM_H0, 1, 31, 1);
		lcd_vcbus_setb(VPU_VPU_PWM_V0, vs[4], 0, 13);
		lcd_vcbus_setb(VPU_VPU_PWM_V0, ve[4], 16, 13);
		lcd_vcbus_write(VPU_VPU_PWM_V1, (ve[5] << 16) | (vs[5]));
		lcd_vcbus_write(VPU_VPU_PWM_V2, (ve[6] << 16) | (vs[6]));
		lcd_vcbus_write(VPU_VPU_PWM_V3, (ve[7] << 16) | (vs[7]));
		lcd_vcbus_setb(VPU_VPU_PWM_H0, 0, 31, 1);
	}
}

static void bl_pwm_vs_config_update(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm)
{
	if (bl_pwm->pwm_port != BL_PWM_VS)
		return;

	if ((bdrv->bl_to_connector & 0xf0) == 0x00) { //lcd
#ifdef CONFIG_AML_LCD
		bl_pwm->pwm_cnt = aml_lcd_driver_get_max_encl_line_cnt(bl_pwm->drv_index);
#endif
	} else if ((bdrv->bl_to_connector & 0xf0) == 0x10) { //eDPTX
#ifdef CONFIG_AML_eDPTX
		struct edptx_drv_s *edp = aml_edptx_get_driver(bl_pwm->drv_index);

		bl_pwm->pwm_cnt = edp->act_timing.v_period;
#endif
	}
}
/*************************  pwm vs control ******************** */

void bl_set_pwm(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm)
{
	if (!bl_pwm)
		return;

	bl_pwm_vs_config_update(bdrv, bl_pwm);
	if (bl_pwm->pwm_cnt == 0) {
		BL_ERR(bdrv, "%s: pwm port %d: pwm_cnt is 0", __func__, bl_pwm->pwm_port);
		return;
	}

	bl_pwm->pwm_duty_save = bl_pwm->pwm_duty;
	bl_pwm_duty_to_pwm_value(bl_pwm);

	switch (bl_pwm->pwm_port) {
	case BL_PWM_VS:

		bl_pwm_vs_set_value(bdrv, bl_pwm);
		break;
	default:
		bl_pwm_common_set_value(bdrv, bl_pwm);
		break;
	}
}

static int bl_pwm_duty_check(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm)
{
	if (bl_pwm->pwm_duty < bl_pwm->pwm_duty_min ||
	    bl_pwm->pwm_duty > bl_pwm->pwm_duty_max) {
		BL_ERR(bdrv, "pwm_duty_check: pwm_port: %d, duty %d out of range [%d~%d]",
			bl_pwm->pwm_port, bl_pwm->pwm_duty,
			bl_pwm->pwm_duty_min, bl_pwm->pwm_duty_max);
		return -1;
	}

	return 0;
}

void bl_pwm_set_level(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm, int level)
{
	int ret;

	if (!bdrv || !bl_pwm)
		return;
	if (bl_pwm->pwm_curve.en)
		ret = bl_pwm_curve_to_pwm_duty(bl_pwm, level);
	else
		ret = bl_level_to_pwm_duty(bdrv, bl_pwm, level);
	if (ret < 0)
		return;
	bl_pwm->pwm_duty = ret;
	if (bl_pwm_duty_check(bdrv, bl_pwm)) {
		bl_pwm->pwm_duty = bl_pwm->pwm_duty_save;
		return;
	}

	BL_DBG(bdrv, "pwm_port 0x%x: level=%d [%d~%d], duty=%d [%d~%d]",
		bl_pwm->pwm_port, level, bl_pwm->bl_level_min, bl_pwm->bl_level_max,
		bl_pwm->pwm_duty, bl_pwm->pwm_duty_min, bl_pwm->pwm_duty_max);

	bl_set_pwm(bdrv, bl_pwm);
}

void bl_pwm_config_init(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm)
{
	if (!bl_pwm) {
		BL_ERR(bdrv, "%s: bl_pwm is NULL", __func__);
		return;
	}
	if (bl_pwm->pwm_port >= BL_PWM_MAX)
		return;

	switch (bl_pwm->pwm_port) {
	case BL_PWM_VS:
		if (bl_pwm->pwm_freq > 8) {
			BL_ERR(bdrv, "bl_pwm_vs wrong freq %d", bl_pwm->pwm_freq);
			bl_pwm->pwm_freq = BL_FREQ_VS_DEFAULT;
		}

		if ((bdrv->bl_to_connector & 0xf0) == 0x00) { //lcd
#ifdef CONFIG_AML_LCD
			struct aml_lcd_drv_s *pdrv = aml_lcd_get_driver(bl_pwm->drv_index);

			bl_pwm->pwm_cnt = pdrv->config.timing.act_timing.v_period;
#endif
		} else if ((bdrv->bl_to_connector & 0xf0) == 0x10) { //eDPTX
#ifdef CONFIG_AML_eDPTX
			struct edptx_drv_s *edp = aml_edptx_get_driver(bl_pwm->drv_index);

			bl_pwm->pwm_cnt = edp->act_timing.v_period;
#endif
		}
		break;
	default:
		bl_pwm->pwm_cnt = div_around(1000000000ULL, bl_pwm->pwm_freq);
		break;
	}

	bl_pwm_common_init(bdrv, bl_pwm);

	BL_DBG(bdrv, "pwm_config_init: pwm_port 0x%x: freq=%u, pwm_cnt=%u",
			bl_pwm->pwm_port, bl_pwm->pwm_freq, bl_pwm->pwm_cnt);
}

int aml_bl_pwm_chip_init(struct aml_lcd_data_s *pdata)
{
	return 0;
}

void bl_pwm_en(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm, int flag)
{
	if (!bl_pwm)
		return;

	BL_DBG(bdrv, "%s: %d, pwm_port 0x%x", __func__, flag, bl_pwm->pwm_port);

	if (bl_pwm->pwm_port == BL_PWM_VS || bl_pwm->pwm_port == BL_PWM_MAX)
		return;
	bl_pwm_common_en(bdrv, bl_pwm, flag);
}
