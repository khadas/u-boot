// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <malloc.h>
#include <asm/amlogic/arch/gpio.h>
#include <fdtdec.h>
#include <dm.h>
#include <dm/device-internal.h>
#include <amlogic/media/vout/lcd/aml_lcd.h>
#include <amlogic/media/vout/backlight/bl_ldim.h>
#include <amlogic/media/vout/panel_utils/panel_utils.h>
#include "../../lcd_common.h"
#include "ldim_drv.h"

static struct aml_ldim_driver_s *ldim_driver;

struct aml_ldim_driver_s *aml_ldim_get_driver(void)
{
	return ldim_driver;
}

static void ldim_brightness_update(struct aml_ldim_driver_s *ldim_drv, int dim)
{
	struct ldim_dev_driver_s *dev_drv = ldim_drv->dev_drv;
	unsigned int size;
	unsigned int i;

	LDIMPR("%s: %d\n", __func__, dim);
	ldim_drv->dim_level = dim;

	size = dev_drv->bl_row * dev_drv->bl_col;
	if (dev_drv->uboot_dim_en == 3) { //local dimming
		//todo
		//get_boot_logo_dimming_data(dev_drv->bl_row, dev_drv->bl_col,
		//			     ldim_drv->bl_matrix);
	} else {
		for (i = 0; i < size; i++)
			ldim_drv->bl_matrix[i] = (unsigned short)dim;
	}

	if (dev_drv->dev_smr)
		dev_drv->dev_smr(ldim_drv, ldim_drv->bl_matrix, size);
	else
		LDIMPR("%s: dev_smr is null\n", __func__);
}

static int ldim_set_level(struct aml_ldim_driver_s *ldim_drv, unsigned int level)
{
	int half = BL_LEVEL_FULL_SCALE >> 1;
	int dim;

	if (dev_drv->uboot_dim_en == 0) //forbidden dimming
		return 0;

	if (level < 0)
		return 0;

	ldim_drv->bl_level = level;
	if (ldim_drv->ldim_on_flag == 0)
		return 0;

	dim = (level  * LD_DATA_MAX + half) / BL_LEVEL_FULL_SCALE;
	dim = dim > LD_DATA_MAX ? LD_DATA_MAX : (dim < LD_DATA_MIN ? LD_DATA_MIN : dim);

	ldim_brightness_update(ldim_drv, dim);
	return 0;
}

static int ldim_power_on(struct aml_ldim_driver_s *ldim_drv)
{
	struct ldim_dev_driver_s *dev_drv = ldim_drv->dev_drv;
	int level;

	if (!dev_drv) {
		LDIMERR("%s: dev_drv is null\n", __func__);
		return -1;
	}

	if (dev_drv->power_on)
		dev_drv->power_on(ldim_drv);
	else
		LDIMERR("%s: device power_on is null\n", __func__);
	ldim_drv->ldim_on_flag = 1;

	switch (dev_drv->uboot_dim_en) {
	case 2: //force dim_default
		level = dev_drv->dim_dft;
		break;
	default: //system restore bl_level overwrite, default
		level = (ldim_drv->bl_level < 0) ? dev_drv->dim_dft : ldim_drv->bl_level;
		break;
	}
	ldim_set_level(ldim_drv, level);

	return 0;
}
static int ldim_power_off(struct aml_ldim_driver_s *ldim_drv)
{
	struct ldim_dev_driver_s *dev_drv = ldim_drv->dev_drv;

	ldim_drv->ldim_on_flag = 0;
	if (dev_drv && dev_drv->power_off)
		dev_drv->power_off(ldim_drv);
	else
		LDIMERR("%s: device power_off is null\n", __func__);

	return 0;
}

static void ldim_config_print(struct aml_ldim_driver_s *ldim_drv)
{
	struct ldim_dev_driver_s *dev_drv = ldim_drv->dev_drv;

	LDIMPR("%s:\n", __func__);
	printf("valid_flag     = %d\n"
		"ldim_on_flag  = %d\n"
		"bl_row        = %d\n"
		"bl_col        = %d\n"
		"bl_level      = %d\n"
		"dim_level     = %d\n"
		"dev_index     = %d\n",
		ldim_drv->valid_flag,
		ldim_drv->ldim_on_flag,
		ldim_drv->config.row,
		ldim_drv->config.col,
		ldim_drv->bl_level,
		ldim_drv->dim_level,
		ldim_drv->config.dev_index);
	if (dev_drv && dev_drv->config_print)
		dev_drv->config_print(dev_drv);
}

#ifdef CONFIG_OF_LIBFDT
static int ldim_config_load_from_dts(char *dt_addr, int child_offset,
				     struct aml_ldim_driver_s *ldim_drv)
{
	char *propdata;

	if (!dt_addr) {
		LDIMERR("dt_addr is null\n");
		return -1;
	}

	if (child_offset < 0) {
		LDIMERR("not find backlight node %s\n", fdt_strerror(child_offset));
		return -1;
	}

	propdata = (char *)fdt_getprop(dt_addr, child_offset, "bl_ldim_zone_row_col", NULL);
	if (!propdata) {
		propdata = (char *)fdt_getprop(dt_addr, child_offset, "bl_ldim_region_row_col", NULL);
		if (!propdata) {
			LDIMERR("failed to get bl_ldim_zone_row_col\n");
			ldim_drv->config.row = 1;
			ldim_drv->config.col = 1;
		} else {
			ldim_drv->config.row = be32_to_cpup((u32*)propdata);
			ldim_drv->config.col = be32_to_cpup((((u32*)propdata)+1));
		}
	} else {
		ldim_drv->config.row = be32_to_cpup((u32*)propdata);
		ldim_drv->config.col = be32_to_cpup((((u32*)propdata)+1));
	}

	propdata = (char *)fdt_getprop(dt_addr, child_offset, "ldim_dev_index", NULL);
	if (!propdata) {
		LDIMERR("failed to get ldim_dev_index\n");
		ldim_drv->config.dev_index = 0xff;
	} else {
		ldim_drv->config.dev_index = be32_to_cpup((u32 *)propdata);
	}

	return 0;
}
#endif

#ifdef CONFIG_AML_LCD_JSON
static int ldim_config_load_from_json(struct aml_ldim_driver_s *ldim_drv, void *parse_mem)
{
	struct json_parse_s *jsp;
	struct json_s *parent;

	jsp = (struct json_parse_s *)parse_mem;
	if (!json_parse_ok(jsp)) {
		LDIMERR("panel0 json not ready\n");
		return -1;
	}

	parent = json_path_to_node(jsp, jsp->root,  "/backlight/ldim_dev/basic_info");
	if (!parent) {
		LDIMERR("failed find /backlight/ldim_dev/basic_info\n");
		return -1;
	}

	parent = json_get_object_child(jsp, parent, "row_col");
	if (!parent)
		return -1;

	ldim_drv->config.row = json_get_arr_u32(jsp, parent, 0, 0);
	ldim_drv->config.col = json_get_arr_u32(jsp, parent, 1, 0);
	ldim_drv->config.dev_index = 0;
	LDIMPR("%s dev_index:%d,  row:%d, col: %d\n",
	       __func__, ldim_drv->config.dev_index, ldim_drv->config.row, ldim_drv->config.col);

	return 0;
}
#else
static inline int ldim_config_load_from_json(struct aml_ldim_driver_s *ldim_drv, void *parse_mem)
{
	return -1;
}
#endif

#ifdef CONFIG_CMD_AML_MODEL
static int ldim_config_load_from_ini(struct aml_ldim_driver_s *ldim_drv, void *parse_mem)
{
	void *inip, *psec;

	inip = parse_mem;
	if (!inip)
		return -1;

	psec = lcd_ini_get_section(inip, "Backlight_Attr");
	if (!psec) {
		LDIMERR("%s: not find Backlight_Attr\n", __func__);
		return -1;
	}

	ldim_drv->config.row = lcd_ini_get_val(inip, psec, "bl_ldim_row", 0);
	ldim_drv->config.col = lcd_ini_get_val(inip, psec, "bl_ldim_col", 0);
	ldim_drv->config.dev_index = lcd_ini_get_val(inip, psec, "bl_ldim_dev_index", 0xff);
	LDIMPR("%s dev_index:%d,  row:%d, col: %d\n",
	       __func__, ldim_drv->config.dev_index, ldim_drv->config.row, ldim_drv->config.col);

	return 0;
}
#else
static inline int ldim_config_load_from_ini(struct aml_ldim_driver_s *ldim_drv, void *parse_mem)
{
	return -1;
}
#endif

int aml_ldim_probe(struct aml_bl_drv_s *bdrv, char *dt_addr, int child_offset,
		unsigned char *key_buf, int config_load)
{
	struct aml_lcd_data_s *pdata = aml_lcd_get_data();
	unsigned int size;
	struct udevice *ldim_dev;
	unsigned char file_type = PANEL_FILE_INVILD;
	void *parse_mem = NULL;
	int ret = -1;

	if (!bdrv)
		return -1;

	ldim_driver = (struct aml_ldim_driver_s *)malloc(sizeof(struct aml_ldim_driver_s));
	if (!ldim_driver) {
		LDIMERR("ldim_driver malloc error\n");
		return -1;
	}
	memset(ldim_driver, 0, sizeof(struct aml_ldim_driver_s));

	ldim_driver->data = pdata;
	ldim_driver->bl_level = -1;
	ldim_driver->dim_level = -1;

	switch (config_load) {
	case LCD_CONFIG_DTS: /* dts */
#ifdef CONFIG_OF_LIBFDT
		ret = ldim_config_load_from_dts(dt_addr, child_offset, ldim_driver);
#endif
		break;
	case LCD_CONFIG_FILE:
		/* individual backlight file detect */
		parse_mem = get_bl_file_parse_mem(0);
		if (parse_mem) {
			file_type = get_bl_file_type(0);
		} else {
			file_type = get_lcd_panel_file_type(0);
			parse_mem = get_panel_file_parse_mem(0);
		}
		if (file_type == PANEL_FILE_JSON)
			ret = ldim_config_load_from_json(ldim_driver, parse_mem);
		else if (file_type == PANEL_FILE_INI)
			ret = ldim_config_load_from_ini(ldim_driver, parse_mem);
		else
			ret = -1;
		break;
	case LCD_CONFIG_BSP: /* bsp */
		LDIMPR("%s: not support bsp config\n", __func__);
		break;
	default:
		break;
	}
	if (ret) {
		LDIMERR("%s failed\n", __func__);
		return -1;
	}

	LDIMPR("get bl_zone row = %d, col = %d, dev_index = %d\n",
	       ldim_driver->config.row, ldim_driver->config.col, ldim_driver->config.dev_index);

	ret = uclass_get_device_by_name(UCLASS_MISC, "local_dimming_device", &ldim_dev);
	if (ret)
		LDIMERR("get ldim_dev device failed\n");

	size = ldim_driver->config.row * ldim_driver->config.col;
	ldim_driver->bl_matrix = (unsigned short *)malloc(sizeof(unsigned short) * size);
	if (!ldim_driver->bl_matrix) {
		LDIMERR("bl_matrix malloc error\n");
		return -1;
	}
	memset(ldim_driver->bl_matrix, 0, sizeof(unsigned short) * size);

	ldim_driver->power_on = ldim_power_on;
	ldim_driver->power_off = ldim_power_off;
	ldim_driver->set_level = ldim_set_level;
	ldim_driver->config_print = ldim_config_print;

	ldim_driver->valid_flag = 1;

	LDIMPR("%s is ok\n", __func__);

	return ret;
}

