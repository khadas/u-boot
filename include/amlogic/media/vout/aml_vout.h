/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#ifndef __AML_VOUT_H_
#define __AML_VOUT_H_

#include <amlogic/media/vout/aml_vinfo.h>
#include <amlogic/media/vout/vinfo.h>
#define VOUT_VIU1_SEL    1
#define VOUT_VIU2_SEL    2
#define VOUT_VIU3_SEL    3

#define VOUT_MAX_CNT     3

#define CONNECTOR_DEV_MASK     0x0f00
#define CONNECTOR_SUB_DEV_MASK 0x00f0
#define CONNECTOR_ENC_IDX_MASK 0x000f

#define CONNECTOR_DEV_INVALID  0x0f00
#define CONNECTOR_DEV_LCD      0x0100
#define CONNECTOR_DEV_eDP      0x0200
#define CONNECTOR_DEV_HDMI     0x0300
#define CONNECTOR_DEV_CVBS     0x0400
#define CONNECTOR_DEV_DP       0x0500
#define CONNECTOR_DEV_DUMMY    0x0500

#define CONNECTOR_SUB_DEV_INVALID    0x0f00
#define CONNECTOR_SUB_DEV_LCD_LVDS   0x0000
#define CONNECTOR_SUB_DEV_LCD_VBYONE 0x0010
#define CONNECTOR_SUB_DEV_LCD_MIPI   0x0020
#define CONNECTOR_SUB_DEV_LCD_EDP    0x0030
#define CONNECTOR_SUB_DEV_HDMI       0x0000
#define CONNECTOR_SUB_DEV_CVBS       0x0000

#ifndef CONNECTOR0_OSD
#define CONNECTOR0_OSD "osd0"
#endif
#ifndef CONNECTOR1_OSD
#define CONNECTOR1_OSD "viu2_osd0"
#endif
#ifndef CONNECTOR2_OSD
#define CONNECTOR2_OSD "viu3_osd0"
#endif

unsigned short vout_connector_check(unsigned char vout_index);
void vout_pr_connector_and_vmode(void);
void board_vout_prepare(void);

void vout_init(void);
void vout_vinfo_dump(void);
int vout_get_current_axis(int *axis);
void vout_set_current_vmode(int mode);
struct vinfo_s *vout_get_current_vinfo(void);
void vout_viu_mux(int index, unsigned int mux_sel);
extern unsigned long get_fb_addr(void);

void vout_probe(void);
// int aml_vout_prepare(uint8_t vout_idx, char *mode);
int aml_vout_output(uint8_t vout_idx, char *mode);
int aml_display_process(unsigned char vout_idx);

#endif

