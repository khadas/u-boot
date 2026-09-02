/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#ifndef __AML_PANEL_UTILS_H__
#define __AML_PANEL_UTILS_H__

#include <div64.h>
#include <amlogic/media/vout/panel_utils/lcd_json.h>
#include <amlogic/media/vout/panel_utils/lcd_ini.h>

struct num_str_s {
	int  num;
	char str[32];
};

static inline unsigned long long lcd_do_div(unsigned long long num, unsigned int den)
{
	unsigned long long ret = num;

	if (den == 0)
		return 0;

	do_div(ret, den);

	return ret;
}

static inline unsigned long long div_around(unsigned long long num, unsigned int den)
{
	unsigned long long ret = num + den / 2;

	if (den == 0)
		return 0;
	if (den == 1)
		return num;

	do_div(ret, den);

	return ret;
}

static inline int strnum_get_num(const char *str, struct num_str_s *arr, int size_arr, int dft)
{
	int i = 0;

	if (!str || !arr)
		return dft;

	for (i = 0; i < size_arr; i++) {
		if (strcmp(str, arr[i].str) == 0)
			return arr[i].num;
	}
	return dft;
}

static inline char *strnum_get_str(int num, struct num_str_s *arr, int size_arr, char *dft)
{
	int i = 0;

	if (!arr)
		return dft;

	for (i = 0; i < size_arr; i++) {
		if (num == arr[i].num)
			return arr[i].str;
	}
	return dft;
}

/* lcd model */
const char *get_lcd_config_load(unsigned char type);
int lcd_get_str_array_cnt(const char *data_str);
int lcd_trans_str_array(const char *data_str, unsigned int *data_buf, int cnt_max);
unsigned int lcd_get_str_array_index(const char *data_str, unsigned int index,
				     unsigned int def_val);

void mem_dump(unsigned char *addr, int size);
void panel_param_mem_dump(const char *key_name);
int is_panel_param_mem_ok(void);
void update_panel_param_to_kernel(void);
void lcd_panel_param_test(char *name);

int path_name_compose(const char *path, const char *name, char *path_name);
int set_panel_file_parse_mem(int index, void *parse_mem, int size, unsigned char type);
void *get_panel_file_parse_mem(int index);
void rm_panel_file_parse_mem(int index);
int panel_file_parse_mem_save(void);

int set_bl_file_parse_mem(int index, void *parse_mem, int size, unsigned char type);
void *get_bl_file_parse_mem(int index);
void rm_bl_file_parse_mem(int index);
void *bl_file_parse(int index);

int panel_param_mem_put(unsigned char *mem, const char *name, u32 len);
unsigned char *panel_param_mem_get(const char *name, u32 *len);
int panel_param_mem_modify(unsigned char *mem, const char *name, u32 len);

unsigned char panel_config_load_detect(int index, int dt_sta, const char *func_name);

#endif

