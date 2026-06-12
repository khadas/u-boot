/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#ifndef _LCD_MODEL_H_
#define _LCD_MODEL_H_

#define PANEL_ERR(idx, fmt, ...)   printf("[PANEL:%d](err) " fmt "\n", idx, ##__VA_ARGS__)
#define PANEL_PR(idx, fmt, ...)    printf("[PANEL:%d] " fmt "\n", idx, ##__VA_ARGS__);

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

int panel_param_mem_put(unsigned char *mem, const char *name, u32 len);
unsigned char *panel_param_mem_get(const char *name, u32 *len);
int panel_param_mem_modify(unsigned char *mem, const char *name, u32 len);

#ifdef CONFIG_AML_LCD_JSON
struct json_parse_s *get_panel_jsp(int index);
struct json_parse_s *panel_json_parse(int index);
int panel_json_mem_save(void *parse_mem, int index);
void panel_json_mem_free(void *parse_mem);
#endif

#endif
