// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <malloc.h>
#include <dm.h>
#include <asm/gpio.h>
#include <fdtdec.h>
#include <amlogic/media/vout/lcd/aml_lcd.h>
#ifdef CONFIG_AML_LCD_BL_LDIM
#include <amlogic/media/vout/lcd/bl_ldim.h>
#endif
#ifdef CONFIG_AML_LCD_BL_EXTERN
#include <amlogic/media/vout/lcd/bl_extern.h>
#endif
#include "lcd_bl.h"
#include "../lcd_reg.h"
#include "../lcd_common.h"
#include "env.h"

static int bl_index_lut[LCD_MAX_DRV];
static struct aml_bl_drv_s *bl_driver[LCD_MAX_DRV];

struct aml_bl_drv_s *aml_bl_get_driver(int index)
{
	if (index >= LCD_MAX_DRV)
		return NULL;
	if (!bl_driver[index])
		return NULL;
	if (bl_driver[index]->config.method >= BL_CTRL_MAX)
		return NULL;

	return bl_driver[index];
}

int aml_bl_get_state(int index)
{
	struct aml_bl_drv_s *bdrv = aml_bl_get_driver(index);

	if (!bdrv)
		return 0;

	return bdrv->state;
}

static struct bl_config_s *bl_check_valid(struct aml_bl_drv_s *bdrv)
{
	struct bl_config_s *bconf;
	unsigned int bconf_flag = 1;
#ifdef CONFIG_AML_LCD_BL_EXTERN
	struct aml_bl_extern_driver_s *bl_ext;
#endif
#ifdef CONFIG_AML_LCD_BL_LDIM
	struct aml_ldim_driver_s *ldim_drv;
#endif
	int i;

	if (!bdrv)
		return NULL;

	bconf = &bdrv->config;
	switch (bconf->method) {
	case BL_CTRL_PWM:
		if (!bconf->bl_pwm) {
			BLERR("no bl_pwm struct\n");
			bconf_flag = 0;
		}
		break;
	case BL_CTRL_PWM_COMBO:
		if (!bconf->bl_pwm_combo0) {
			BLERR("no bl_pwm_combo_0 struct\n");
			bconf_flag = 0;
		}
		if (!bconf->bl_pwm_combo1) {
			BLERR("no bl_pwm_combo_1 struct\n");
			bconf_flag = 0;
		}
		break;
	case BL_CTRL_PWM_ARRAY:
		for (i = 0; i < 4; i++) {
			if (!bconf->bl_pwm_array[i]) {
				BLERR("no bl_pwm_array_%d struct\n", i);
				bconf_flag = 0;
			}
		}
		break;
	case BL_CTRL_GPIO:
		break;
#ifdef CONFIG_AML_LCD_BL_LDIM
	case BL_CTRL_LOCAL_DIMMING:
		if (bdrv->index > 0) {
			BLERR("no ldim driver\n");
			bconf_flag = 0;
			break;
		}
		ldim_drv = aml_ldim_get_driver();
		if (!ldim_drv) {
			BLERR("no ldim driver\n");
			bconf_flag = 0;
		}
		break;
#endif
#ifdef CONFIG_AML_LCD_BL_EXTERN
	case BL_CTRL_EXTERN:
		bl_ext = aml_bl_extern_get_driver();
		if (!bl_ext) {
			BLERR("no bl_extern driver\n");
			bconf_flag = 0;
		}
		break;
#endif
	default:
		if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL)
			BLPR("invalid control_method: %d\n", bconf->method);
		bconf_flag = 0;
		break;
	}

	if (!bconf_flag)
		bconf = NULL;

	return bconf;
}

static void bl_pwm_pinmux_gpio_set(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm,
				   int gpio_level)
{
	int gpio;
	char *str;
	int i;

	if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL) {
		BLPR("pwm_to_gpio: pwm port=0x%x, duty=%d, switch to gpio %d, pinmux_flag=%d\n",
		     bl_pwm->pwm_port, bl_pwm->pwm_duty, gpio_level, bl_pwm->pinmux_flag);
	}
	if (bl_pwm->pinmux_flag > 0) {
		i = 0;
		while (i < LCD_PINMUX_NUM) {
			if (bl_pwm->pinmux_clr[i][0] == LCD_PINMUX_END)
				break;
			lcd_pinmux_clr_mask(bl_pwm->pinmux_clr[i][0], bl_pwm->pinmux_clr[i][1]);
			if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL) {
				BLPR("%s: port=0x%x, pinmux_clr=0x%x,0x%08x\n",
				     __func__, bl_pwm->pwm_port,
				     bl_pwm->pinmux_clr[i][0], bl_pwm->pinmux_clr[i][1]);
			}
			i++;
		}
		bl_pwm->pinmux_flag = 0;
	}
	/* set gpio */
	if (bl_pwm->pwm_gpio >= BL_GPIO_NUM_MAX) {
		gpio = LCD_GPIO_MAX;
	} else {
		str = bdrv->config.gpio_name[bl_pwm->pwm_gpio];
		gpio = lcd_gpio_name_map_num(str);
	}
	if (gpio < LCD_GPIO_MAX)
		lcd_gpio_set(gpio, gpio_level);
}

static void bl_pwm_pinmux_gpio_clr(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm)
{
	int i;

	if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL) {
		BLPR("pwm_port=0x%x, set as pwm, pinmux_flag=%d\n",
		     bl_pwm->pwm_port, bl_pwm->pinmux_flag);
	}
	if (bl_pwm->pinmux_flag > 0)
		return;

	/* set pinmux */
	i = 0;
	while (i < LCD_PINMUX_NUM) {
		if (bl_pwm->pinmux_clr[i][0] == LCD_PINMUX_END)
			break;
		lcd_pinmux_clr_mask(bl_pwm->pinmux_clr[i][0], bl_pwm->pinmux_clr[i][1]);
		if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL) {
			BLPR("%s: port=0x%x, pinmux_clr=0x%x,0x%08x\n",
			     __func__, bl_pwm->pwm_port,
			     bl_pwm->pinmux_clr[i][0], bl_pwm->pinmux_clr[i][1]);
		}
		i++;
	}
	i = 0;
	while (i < LCD_PINMUX_NUM) {
		if (bl_pwm->pinmux_set[i][0] == LCD_PINMUX_END)
			break;
		lcd_pinmux_set_mask(bl_pwm->pinmux_set[i][0], bl_pwm->pinmux_set[i][1]);
		if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL) {
			BLPR("%s: port=0x%x, pinmux_set=0x%x,0x%08x\n",
			     __func__, bl_pwm->pwm_port,
			     bl_pwm->pinmux_set[i][0], bl_pwm->pinmux_set[i][1]);
		}
		i++;
	}
	bl_pwm->pinmux_flag = 1;
}

void bl_set_pwm_gpio_check(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm)
{
	unsigned int gpio_level;

	if (!bl_pwm)
		return;

	switch (bl_pwm->pwm_duty) {
	case 0:
		gpio_level = (bl_pwm->pwm_method == BL_PWM_NEGATIVE) ? 1 : 0;
		bl_pwm_pinmux_gpio_set(bdrv, bl_pwm, gpio_level);
		break;
	case BL_PWM_DUTY_FULL_SCALE:
		gpio_level = (bl_pwm->pwm_method == BL_PWM_NEGATIVE) ? 0 : 1;
		bl_pwm_pinmux_gpio_set(bdrv, bl_pwm, gpio_level);
		break;
	default:
		bl_pwm_pinmux_gpio_clr(bdrv, bl_pwm);
		break;
	}
}

static void bl_pwm_clr_pinmux(struct bl_pwm_config_s *pwm,
			char gpio_names[][LCD_CPU_GPIO_NAME_MAX])
{
	int i, gpio;
	char *str;

	for (i = 0; i < LCD_PINMUX_NUM; i++) {
		if (pwm->pinmux_clr[i][0] == LCD_PINMUX_END)
			break;

		lcd_pinmux_clr_mask(pwm->pinmux_clr[i][0], pwm->pinmux_clr[i][1]);

		if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL) {
			BLPR("%s: port=0x%x, pinmux_clr=0x%x, 0x%08x\n",
				__func__, pwm->pwm_port,
				pwm->pinmux_clr[i][0], pwm->pinmux_clr[i][1]);
		}
	}
	pwm->pinmux_flag = 0;

	if (pwm->pwm_gpio >= BL_GPIO_NUM_MAX) {
		gpio = LCD_GPIO_MAX;
	} else {
		str = gpio_names[pwm->pwm_gpio];
		gpio = lcd_gpio_name_map_num(str);
	}

	if (gpio < LCD_GPIO_MAX)
		lcd_gpio_set(gpio, pwm->pwm_gpio_off);
}

static void bl_pwm_pinmux_ctrl(struct aml_bl_drv_s *bdrv, int status)
{
	struct bl_config_s *bconf = &bdrv->config;
	int i;

	if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL)
		BLPR("%s: %d\n", __func__, status);

	if (status) {
		switch (bconf->method) {
		case BL_CTRL_PWM:
			bl_set_pwm_gpio_check(bdrv, bconf->bl_pwm);
			break;
		case BL_CTRL_PWM_COMBO:
			bl_set_pwm_gpio_check(bdrv, bconf->bl_pwm_combo0);
			bl_set_pwm_gpio_check(bdrv, bconf->bl_pwm_combo1);
			break;
		case BL_CTRL_PWM_ARRAY:
			for (i = 0; i < 4; i++) {
				if (bconf->bl_pwm_array[i])
					bl_set_pwm_gpio_check(bdrv, bconf->bl_pwm_array[i]);
			}
			break;
		default:
			break;
		}
	} else {
		switch (bconf->method) {
		case BL_CTRL_PWM:
			bl_pwm_clr_pinmux(bconf->bl_pwm, bconf->gpio_name);
			break;
		case BL_CTRL_PWM_COMBO:
			bl_pwm_clr_pinmux(bconf->bl_pwm_combo0, bconf->gpio_name);
			bl_pwm_clr_pinmux(bconf->bl_pwm_combo1, bconf->gpio_name);
			break;
		case BL_CTRL_PWM_ARRAY:
			for (i = 0; i < 4; i++) {
				if (bconf->bl_pwm_array[i])
					bl_pwm_clr_pinmux(bconf->bl_pwm_array[i], bconf->gpio_name);
			}
			break;
		default:
			break;
		}
	}
}

static void bl_pwm_config_update(struct aml_bl_drv_s *bdrv)
{
#ifdef CONFIG_AML_LCD_BL_LDIM
	struct aml_ldim_driver_s *ldim_drv;
#endif
	int i;

	switch (bdrv->config.method) {
	case BL_CTRL_PWM:
		bl_pwm_config_init(bdrv->config.bl_pwm);
		break;
	case BL_CTRL_PWM_COMBO:
		bl_pwm_config_init(bdrv->config.bl_pwm_combo0);
		bl_pwm_config_init(bdrv->config.bl_pwm_combo1);
		break;
	case BL_CTRL_PWM_ARRAY:
		for (i = 0; i < 4; i++) {
			if (bdrv->config.bl_pwm_array[i])
				bl_pwm_config_init(bdrv->config.bl_pwm_array[i]);
		}
	break;
#ifdef CONFIG_AML_LCD_BL_LDIM
	case BL_CTRL_LOCAL_DIMMING:
		if (bdrv->index > 0) {
			BLERR("no ldim driver\n");
			break;
		}
		ldim_drv = aml_ldim_get_driver();
		if (!ldim_drv || !ldim_drv->dev_drv) {
			BLERR("ldim_drv or dev_drv is null\n");
			break;
		}
		if (ldim_drv->dev_drv->ldim_pwm_config.pwm_port >= BL_PWM_MAX)
			break;
		bl_pwm_config_init(&ldim_drv->dev_drv->ldim_pwm_config);
		if (ldim_drv->dev_drv->analog_pwm_config.pwm_port < BL_PWM_VS)
			bl_pwm_config_init(&ldim_drv->dev_drv->analog_pwm_config);
		break;
#endif
	default:
		break;
	}
}

int bl_bri_level_input_scale(struct aml_bl_drv_s *bdrv, int level)
{
	int out_level, half;
	unsigned long long temp = BL_LEVEL_FULL_SCALE;

	if (!bdrv || bdrv->config.level_in_scale == 0)
		return 0;
	if (level < 0)
		return level;

	half = (bdrv->config.level_in_scale + 1) >> 1;
	out_level = lcd_do_div(level * temp + half, bdrv->config.level_in_scale);
	return out_level;
}

int bl_bri_level_output_scale(struct aml_bl_drv_s *bdrv, int level)
{
	int in_level, half = (BL_LEVEL_FULL_SCALE + 1) >> 1;
	unsigned long long temp;

	if (!bdrv || bdrv->config.level_in_scale == 0)
		return 0;
	if (level < 0)
		return level;

	temp = bdrv->config.level_in_scale;
	in_level = lcd_do_div(level * temp + half, BL_LEVEL_FULL_SCALE);
	return in_level;
}

static void bl_set_level(struct aml_bl_drv_s *bdrv, int level)
{
	struct bl_config_s *bconf;
#ifdef CONFIG_AML_LCD_BL_EXTERN
	struct aml_bl_extern_driver_s *bl_ext;
#endif
#ifdef CONFIG_AML_LCD_BL_LDIM
	struct aml_ldim_driver_s *ldim_drv;
#endif
	int new_level = level, i;

	bconf = bl_check_valid(bdrv);
	if (!bconf)
		return;
	if (level < 0)
		return;

	BLPR("set level: %u, last level: %u\n", level, bdrv->level);
	/* level range check */
	if (level > bconf->level_max)
		new_level = bconf->level_max;
	if (level < bconf->level_min)
		new_level = bconf->level_min;
	BLPR("[%d]: set_level: %d(<-%d), last level: %d\n",
	     bdrv->index, new_level, level, bdrv->level);
	bdrv->level = new_level;

	switch (bconf->method) {
	case BL_CTRL_GPIO:
		break;
	case BL_CTRL_PWM:
		bl_pwm_set_level(bdrv, bconf->bl_pwm, new_level);
		break;
	case BL_CTRL_PWM_COMBO:
		bl_pwm_set_level(bdrv, bconf->bl_pwm_combo0, new_level);
		bl_pwm_set_level(bdrv, bconf->bl_pwm_combo1, new_level);
		break;
	case BL_CTRL_PWM_ARRAY:
		for (i = 0; i < 4; i++)
			bl_pwm_set_level(bdrv, bconf->bl_pwm_array[i], new_level);
		break;
#ifdef CONFIG_AML_LCD_BL_LDIM
	case BL_CTRL_LOCAL_DIMMING:
		if (bdrv->index > 0) {
			BLERR("no ldim driver\n");
			break;
		}
		ldim_drv = aml_ldim_get_driver();
		if (ldim_drv->set_level)
			ldim_drv->set_level(ldim_drv, new_level);
		else
			BLERR("ldim set_level is null\n");
		break;
#endif
#ifdef CONFIG_AML_LCD_BL_EXTERN
	case BL_CTRL_EXTERN:
		bl_ext = aml_bl_extern_get_driver();
		if (bl_ext->set_level)
			bl_ext->set_level(new_level);
		else
			BLERR("bl_extern set_level is null\n");
		break;
#endif
	default:
		if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL)
			BLERR("wrong backlight control method\n");
		break;
	}
}

static void bl_power_en_ctrl(struct bl_config_s *bconf, int status)
{
	int gpio;
	char *str;

	if (bconf->en_gpio >= BL_GPIO_NUM_MAX) {
		gpio = LCD_GPIO_MAX;
	} else {
		str = bconf->gpio_name[bconf->en_gpio];
		gpio = lcd_gpio_name_map_num(str);
	}

	if (gpio >= LCD_GPIO_MAX)
		return;
	if (status)
		lcd_gpio_set(gpio, bconf->en_gpio_on);
	else
		lcd_gpio_set(gpio, bconf->en_gpio_off);
}

static void bl_pwm_en_ctrl(struct bl_config_s *bconf, int status)
{
	int i;
	switch (bconf->method) {
	case BL_CTRL_PWM:
		bl_pwm_en(bconf->bl_pwm, status);
		break;
	case BL_CTRL_PWM_COMBO:
		bl_pwm_en(bconf->bl_pwm_combo0, status);
		bl_pwm_en(bconf->bl_pwm_combo1, status);
		break;
	case BL_CTRL_PWM_ARRAY:
		for (i = 0; i < 4; i++)
			bl_pwm_en(bconf->bl_pwm_array[i], status);
		break;
	default:
		break;
	}
}

static void bl_power_ctrl(struct aml_bl_drv_s *bdrv, int status)
{
	int gpio, value;
	struct bl_config_s *bconf;
#ifdef CONFIG_AML_LCD_BL_EXTERN
	struct aml_bl_extern_driver_s *bl_ext;
#endif
#ifdef CONFIG_AML_LCD_BL_LDIM
	struct aml_ldim_driver_s *ldim_drv;
#endif

	bconf = bl_check_valid(bdrv);
	if (!bconf)
		return;

	gpio = bconf->en_gpio;
	value = status ? bconf->en_gpio_on : bconf->en_gpio_off;
	if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL)
		BLPR("status=%d gpio=%d value=%d\n", status, gpio, value);

	if (status) {
		/* bl_off_policy */
		if (bdrv->bl_off_policy != BL_OFF_POLICY_NONE) {
			BLPR("bl_off_policy=%d for bl_off\n", bdrv->bl_off_policy);
			return;
		}

		bdrv->state = 1;
		bl_pwm_en_ctrl(bconf, 1);
		/* check if factory test */
		if (bdrv->factory_bl_on_delay >= 0) {
			BLPR("%s: factory power_on_delay!\n", __func__);
			if (bdrv->factory_bl_on_delay > 0)
				mdelay(bdrv->factory_bl_on_delay);
		} else {
			if (bconf->power_on_delay > 0)
				mdelay(bconf->power_on_delay);
		}

		switch (bconf->method) {
		case BL_CTRL_GPIO:
			bl_power_en_ctrl(bconf, 1);
			break;
		case BL_CTRL_PWM:
		case BL_CTRL_PWM_COMBO:
		case BL_CTRL_PWM_ARRAY:
			if (bconf->en_sequence_reverse) {
				/* step 1: power on enable */
				bl_power_en_ctrl(bconf, 1);
				if (bconf->pwm_on_delay > 0)
					mdelay(bconf->pwm_on_delay);
				/* step 2: power on pwm */
				bl_pwm_pinmux_ctrl(bdrv, 1);
			} else {
				/* step 1: power on pwm */
				bl_pwm_pinmux_ctrl(bdrv, 1);
				if (bconf->pwm_on_delay > 0)
					mdelay(bconf->pwm_on_delay);
				/* step 2: power on enable */
				bl_power_en_ctrl(bconf, 1);
			}
			break;
#ifdef CONFIG_AML_LCD_BL_LDIM
		case BL_CTRL_LOCAL_DIMMING:
			if (bdrv->index > 0) {
				BLERR("no ldim driver\n");
				break;
			}
			ldim_drv = aml_ldim_get_driver();
			if (bconf->en_sequence_reverse) {
				/* step 1: power on enable */
				bl_power_en_ctrl(bconf, 1);
				/* step 2: power on ldim */
				if (ldim_drv->power_on)
					ldim_drv->power_on(ldim_drv);
				else
					BLERR("ldim power on is null\n");
			} else {
				/* step 1: power on ldim */
				if (ldim_drv->power_on)
					ldim_drv->power_on(ldim_drv);
				else
					BLERR("ldim power on is null\n");
				/* step 2: power on enable */
				bl_power_en_ctrl(bconf, 1);
			}
			break;
#endif
#ifdef CONFIG_AML_LCD_BL_EXTERN
		case BL_CTRL_EXTERN:
			bl_ext = aml_bl_extern_get_driver();
			if (bconf->en_sequence_reverse) {
				/* step 1: power on enable */
				bl_power_en_ctrl(bconf, 1);
				/* step 2: power on bl_extern */
				if (bl_ext->power_on)
					bl_ext->power_on();
				else
					BLERR("bl_extern power on is null\n");
			} else {
				/* step 1: power on bl_extern */
				if (bl_ext->power_on)
					bl_ext->power_on();
				else
					BLERR("bl_extern power on is null\n");
				/* step 2: power on enable */
				bl_power_en_ctrl(bconf, 1);
			}
			break;
#endif
		default:
			if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL)
				BLERR("wrong backlight control method\n");
			break;
		}
	} else {
		bdrv->state = 0;
		switch (bconf->method) {
		case BL_CTRL_GPIO:
			bl_power_en_ctrl(bconf, 0);
			break;
		case BL_CTRL_PWM:
		case BL_CTRL_PWM_COMBO:
		case BL_CTRL_PWM_ARRAY:
			if (bconf->en_sequence_reverse == 1) {
				/* step 1: power off pwm */
				bl_pwm_pinmux_ctrl(bdrv, 0);
				if (bconf->pwm_off_delay > 0)
					mdelay(bconf->pwm_off_delay);
				/* step 2: power off enable */
				bl_power_en_ctrl(bconf, 0);
			} else {
				/* step 1: power off enable */
				bl_power_en_ctrl(bconf, 0);
				/* step 2: power off pwm */
				if (bconf->pwm_off_delay > 0)
					mdelay(bconf->pwm_off_delay);
				bl_pwm_pinmux_ctrl(bdrv, 0);
			}
			bl_pwm_en_ctrl(bconf, 0);
			break;
#ifdef CONFIG_AML_LCD_BL_LDIM
		case BL_CTRL_LOCAL_DIMMING:
			if (bdrv->index > 0) {
				BLERR("no ldim driver\n");
				break;
			}
			ldim_drv = aml_ldim_get_driver();
			if (bconf->en_sequence_reverse == 1) {
				/* step 1: power off ldim */
				if (ldim_drv->power_off)
					ldim_drv->power_off(ldim_drv);
				else
					BLERR("ldim power off is null\n");
				/* step 2: power off enable */
				bl_power_en_ctrl(bconf, 0);
			} else {
				/* step 1: power off enable */
				bl_power_en_ctrl(bconf, 0);
				/* step 2: power off ldim */
				if (ldim_drv->power_off)
					ldim_drv->power_off(ldim_drv);
				else
					BLERR("ldim power off is null\n");
			}
			break;
#endif
#ifdef CONFIG_AML_LCD_BL_EXTERN
		case BL_CTRL_EXTERN:
			bl_ext = aml_bl_extern_get_driver();
			if (bconf->en_sequence_reverse == 1) {
				/* step 1: power off bl_extern */
				if (bl_ext->power_off)
					bl_ext->power_off();
				else
					BLERR("bl_extern: power off is null\n");
				/* step 2: power off enable */
				bl_power_en_ctrl(bconf, 0);
			} else {
				/* step 1: power off enable */
				bl_power_en_ctrl(bconf, 0);
				/* step 2: power off bl_extern */
				if (bl_ext->power_off)
					bl_ext->power_off();
				else
					BLERR("bl_extern: power off is null\n");
			}
			break;
#endif
		default:
			if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL)
				BLERR("wrong backlight control method\n");
			break;
		}
		if (bconf->power_off_delay > 0)
			mdelay(bconf->power_off_delay);
	}
	if (bconf->bl_hold_on > 0)
		mdelay(bconf->bl_hold_on);

	BLPR("%s: %d\n", __func__, status);
}

static void bl_power_init_on(struct aml_bl_drv_s *bdrv)
{
	int i;

	bl_pwm_config_update(bdrv);

	switch (bdrv->config.method) {
	case BL_CTRL_PWM:
		bl_set_pwm(bdrv->config.bl_pwm);
		break;
	case BL_CTRL_PWM_COMBO:
		bl_set_pwm(bdrv->config.bl_pwm_combo0);
		bl_set_pwm(bdrv->config.bl_pwm_combo1);
		break;
	case BL_CTRL_PWM_ARRAY:
		for (i = 0; i < 4; i++) {
			if (!bdrv->config.bl_pwm_array[i])
				continue;
			bl_set_pwm(bdrv->config.bl_pwm_array[i]);
		}
		break;
	default:
		break;
	}
}

static void bl_power_init_off(struct aml_bl_drv_s *bdrv)
{
	struct bl_config_s *bconf;

	bconf = bl_check_valid(bdrv);
	if (!bconf)
		return;

	if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL) {
		BLPR("[%d]: init_off: gpio=%d value=%d\n",
		      bdrv->index,
		      bconf->en_gpio, bconf->en_gpio_off);
	}

	bdrv->state = 0;
	switch (bconf->method) {
	case BL_CTRL_PWM:
	case BL_CTRL_PWM_COMBO:
	case BL_CTRL_PWM_ARRAY:
		bl_power_en_ctrl(bconf, 0);
		bl_pwm_pinmux_ctrl(bdrv, 0);
		break;
	default:
		bl_power_en_ctrl(bconf, 0);
		break;
	}

	if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL)
		BLPR("%s finish\n", __func__);
}

static struct aml_bl_drv_s *bl_driver_add_single(unsigned char index)
{
	struct aml_bl_drv_s *bdrv = bl_driver[index];

	if (bl_index_lut[index] >= BL_INDEX_INVALID)
		return NULL;

	if (!bdrv) {
		bdrv = (struct aml_bl_drv_s *)malloc(sizeof(struct aml_bl_drv_s));
		if (!bdrv) {
			BLERR("%s: Not enough memory\n", __func__);
			return NULL;
		}
	}
	bl_driver[index] = bdrv;
	memset(bdrv, 0, sizeof(struct aml_bl_drv_s));
	bdrv->index = index;
	bdrv->data = aml_lcd_get_data();

	/* default config */
	bdrv->level = -1;
	bdrv->config.index = bl_index_lut[index];
	bdrv->config.method = BL_CTRL_MAX;
	bdrv->config.level_max = BL_LEVEL_FULL_SCALE;
	bdrv->config.level_min = 0;
	bdrv->config.level_default = -1; //invalid
	bdrv->config.en_gpio = 0xff;
	bdrv->config.extern_index = 0xff;
	bdrv->factory_bl_on_delay = -1;

	return bdrv;
}

static void bl_driver_remove_single(unsigned char index)
{
	free(bl_driver[index]);
	bl_driver[index] = NULL;
}

void aml_bl_probe_single(unsigned char index, int load_id)
{
	struct aml_bl_drv_s *bdrv = bl_driver_add_single(index);
	int ret;

	if (!bdrv)
		return;

	ret = aml_bl_load_config(bdrv, lcd_get_dt_addr(), load_id);
	if (ret) {
		bl_driver_remove_single(index);
		return;
	}
	bl_power_init_off(bdrv);
}

void aml_bl_remove_all(void)
{
	int i;

	for (i = 0; i < LCD_MAX_DRV; i++)
		bl_driver_remove_single(i);
}

int aml_bl_index_add(int drv_index, int conf_index)
{
	if (drv_index >= LCD_MAX_DRV) {
		BLERR("%s: invalid drv_index: %d\n", __func__, drv_index);
		return -1;
	}

	bl_index_lut[drv_index] = conf_index;
	if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL) {
		BLPR("%s: drv_index %d, config index: %d\n",
			__func__, drv_index, conf_index);
	}
	return 0;
}

int aml_bl_index_remove(int drv_index)
{
	if (drv_index >= LCD_MAX_DRV) {
		BLERR("%s: invalid drv_index: %d\n", __func__, drv_index);
		return -1;
	}

	bl_index_lut[drv_index] = BL_INDEX_INVALID;
	if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL)
		BLPR("%s: drv_index %d\n", __func__, drv_index);

	return 0;
}

int aml_bl_init(void)
{
	int i;
	struct aml_lcd_data_s *lcd_data = aml_lcd_get_data();

	aml_bl_pwm_reg_config_init(lcd_data);

	for (i = 0; i < LCD_MAX_DRV; i++) {
		bl_driver_remove_single(i);
		bl_index_lut[i] = BL_INDEX_INVALID;
	}

	return 0;
}

static void bl_state_sync_with_bootctrl(int index, int state)
{
	struct aml_lcd_drv_s *pdrv = aml_lcd_get_driver(index);

	if (pdrv->boot_ctrl.init_level == LCD_INIT_LEVEL_PREBOOT && state) {
		pdrv->boot_ctrl.init_level = LCD_INIT_LEVEL_NORMAL;
		env_set("lcd_init_level", LCD_INIT_LEVEL_NORMAL);
	}
	lcd_update_ctrl_bootargs(pdrv);

	if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL)
		BLPR("%s: index=%d, init_level=%d, bl_state=%d, state=%d\n",
		     __func__, index, pdrv->boot_ctrl.init_level, pdrv->boot_ctrl.bl_state, state);
}

static void bl_driver_enable_ctrl(int index, int state)
{
	struct aml_bl_drv_s *bdrv;
	int level;

	bdrv = aml_bl_get_driver(index);
	if (!bdrv)
		return;

	if (state) {
		if (bdrv->state) {
			BLPR("already enabled\n");
			return;
		}
		bl_power_init_on(bdrv);
		if (bdrv->config.level_default >= 0) {
			level = bl_bri_level_input_scale(bdrv, bdrv->config.level_default);
			bl_set_level(bdrv, level);
		}
	} else {
		if (!bdrv->state) {
			BLPR("already disabled\n");
			return;
		}
		bl_power_ctrl(bdrv, 0);
	}
}

/* manual cmd api, need sync bootctrl */
void aml_bl_driver_enable(int index)
{
	bl_driver_enable_ctrl(index, 1);
	bl_state_sync_with_bootctrl(index, 1);
}

/* manual cmd api, need sync bootctrl */
void aml_bl_driver_disable(int index)
{
	bl_driver_enable_ctrl(index, 0);
	bl_state_sync_with_bootctrl(index, 0);
}

/* driver flow api, no need sync bootctrl */
void aml_bl_lcd_on_ctrl(int index)
{
	struct aml_lcd_drv_s *pdrv = aml_lcd_get_driver(index);

	if (pdrv->boot_ctrl.init_level == LCD_INIT_LEVEL_PREBOOT) {
		BLPR("[%d]: preboot bypass backlight on\n", index);
		return;
	}
	bl_driver_enable_ctrl(index, 1);
}

/* driver flow api, no need sync bootctrl */
void aml_bl_lcd_off_ctrl(int index)
{
	bl_driver_enable_ctrl(index, 0);
}

void aml_bl_set_level(int index, int level)
{
	struct aml_bl_drv_s *bdrv;
	int level_new;

	bdrv = aml_bl_get_driver(index);
	if (!bdrv)
		return;

	level_new = bl_bri_level_input_scale(bdrv, level);
	bl_set_level(bdrv, level_new);
}

int aml_bl_get_level(int index)
{
	struct aml_bl_drv_s *bdrv;

	bdrv = aml_bl_get_driver(index);
	if (!bdrv)
		return 0;

	return bl_bri_level_output_scale(bdrv, bdrv->level);
}

void aml_bl_config_print(int index)
{
	struct aml_bl_drv_s *bdrv;

	bdrv = aml_bl_get_driver(index);
	if (!bdrv)
		return;

	bl_config_print(bdrv);
}
