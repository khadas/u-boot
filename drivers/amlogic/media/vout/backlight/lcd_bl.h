/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#ifndef _AML_LCD_BL_H
#define _AML_LCD_BL_H
#include <amlogic/media/vout/lcd/aml_lcd.h>

// struct num_str_s {
// 	int  num;
// 	char str[32];
// };

// static inline unsigned long long lcd_do_div(unsigned long long num, unsigned int den)
// {
// 	unsigned long long ret = num;

// 	if (den == 0)
// 		return 0;

// 	do_div(ret, den);

// 	return ret;
// }

// static inline unsigned long long div_around(unsigned long long num, unsigned int den)
// {
// 	unsigned long long ret = num + den / 2;

// 	if (den == 0)
// 		return 0;
// 	if (den == 1)
// 		return num;

// 	do_div(ret, den);

// 	return ret;
// }

// int strnum_get_num(const char *str, struct num_str_s *arr, int size_arr, int dft)
// {
// 	int i = 0;

// 	if (!str || !arr)
// 		return dft;

// 	for (i = 0; i < size_arr; i++) {
// 		if (strcmp(str, arr[i].str) == 0)
// 			return arr[i].num;
// 	}
// 	return dft;
// }

// char *strnum_get_str(int num, struct num_str_s *arr, int size_arr, char *dft)
// {
// 	int i = 0;

// 	if (!arr)
// 		return dft;

// 	for (i = 0; i < size_arr; i++) {
// 		if (num == arr[i].num)
// 			return arr[i].str;
// 	}
// 	return dft;
// }


static inline int lcd_s32_constraint(int v, int min, int max)
{
	return v > max ? max : v < min ? min : v;
}

#define BL_GPIO_OUTPUT_LOW      0
#define BL_GPIO_OUTPUT_HIGH     1
#define BL_GPIO_INPUT           2
#define BL_GPIO_MAX             0xff
int bl_gpio_set(int gpio, int value);
int bl_gpio_name_map_num(const char *name);

void bl_config_print(struct aml_bl_drv_s *bdrv);
int aml_bl_post_load_config(struct aml_bl_drv_s *bdrv, char *dt_addr, unsigned int load_id);

void bl_set_pwm_gpio_check(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm);

enum bl_pwm_port_e bl_pwm_str_to_num(const char *str);
char *bl_pwm_num_to_str(unsigned int num);
int bl_str_to_pwm_method(const char *str, int def_val);
void bl_set_pwm(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm);
void bl_pwm_set_level(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm, int level);
void bl_pwm_en(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm, int flag);
void bl_pwm_config_init(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm);
void bl_pwm_curve_duty_init(struct bl_pwm_config_s *bl_pwm);
void bl_pwm_curve_level_init(struct bl_pwm_config_s *bl_pwm);
// void bl_pwm_reg_print(struct bl_pwm_config_s *bl_pwm);
void bl_pwm_vs_reg_dump(void);


void bl_set_pwm_dm_drv(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm);
void bl_pwm_set_level_dm_drv(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm, int level);
void bl_pwm_common_en(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm, int flag);
void bl_pwm_init_dm_drv(struct aml_bl_drv_s *bdrv, struct bl_pwm_config_s *bl_pwm);


int bl_bri_level_input_scale(struct aml_bl_drv_s *bdrv, int level);
int bl_bri_level_output_scale(struct aml_bl_drv_s *bdrv, int level);
unsigned int bl_pwm_duty_input_scale(struct aml_bl_drv_s *bdrv, unsigned int duty);
unsigned int bl_pwm_duty_output_scale(struct aml_bl_drv_s *bdrv, unsigned int duty);
int lcd_bl_base_config_load_from_dts(struct aml_bl_drv_s *bdrv, char *dtaddr);

#endif
