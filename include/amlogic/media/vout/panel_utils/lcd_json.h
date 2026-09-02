/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#ifndef __LCD_JSON__H
#define __LCD_JSON__H

#include <amlogic/media/vout/panel_utils/json_parse.h>

struct json_parse_s *get_panel_jsp(int index);
struct json_parse_s *get_bl_jsp(int index);
struct json_parse_s *panel_json_parse(int index);
int save_panel_json_mem(void *parse_mem, int index);
void panel_json_mem_free(void *parse_mem);

void *parse_bl_json_file(int index, const char *file_bl);
int save_bl_json_mem(void *parse_mem, int index);

#endif //__LCD_JSON__H
