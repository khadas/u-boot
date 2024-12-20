// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <malloc.h>
#include <dm.h>
#include <asm/gpio.h>
#include <fdtdec.h>
#include <amlogic/media/vout/lcd/aml_lcd.h>
#include <amlogic/media/vout/lcd/lcd_extern.h>
#include "lcd_extern.h"
#include "../lcd_common.h"

#if defined(CONFIG_AML_LCD_JSON) || defined(CONFIG_CMD_AML_MODEL)
struct lcd_extern_pmu_bin_s {
	char *name;
	char *path;
	int cnt;
	int name_len;
	int path_len;
};

static struct lcd_extern_pmu_bin_s ext_pmu_bins = {
	.name_len = 64,
	.path_len = 256,
};
#endif

#ifdef CONFIG_OF_LIBFDT
int lcd_extern_get_dts_child(char *dtaddr, char *snode, int index)
{
	int nodeoffset;
	char child_node[30];
	char *propdata;

	sprintf(child_node, "%s/extern_%d", snode, index);
	nodeoffset = fdt_path_offset(dtaddr, child_node);
	if (nodeoffset < 0) {
		EXTERR("dts: not find  node %s\n", child_node);
		return nodeoffset;
	}

	propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "index", NULL);
	if (!propdata) {
		EXTERR("get index failed, exit\n");
		return -1;
	}
	if (be32_to_cpup((u32 *)propdata) != index) {
		EXTERR("index not match, exit\n");
		return -1;
	}

	return nodeoffset;
}

static int lcd_extern_get_init_dts(char *dtaddr, struct lcd_extern_driver_s *edrv)
{
	int parent_offset;
	char *propdata, *p;
	const char *str;
	char snode[15];
	int i;

	if (edrv->index == 0)
		sprintf(snode, "/lcd_extern");
	else
		sprintf(snode, "/lcd%d_extern", edrv->index);

	parent_offset = fdt_path_offset(dtaddr, snode);
	if (parent_offset < 0) {
		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
			EXTERR("not find %s node: %s\n",
			       snode, fdt_strerror(parent_offset));
		}
		return -1;
	}

	propdata = (char *)fdt_getprop(dtaddr, parent_offset, "i2c_bus", NULL);
	if (!propdata)
		edrv->i2c_bus = LCD_EXTERN_I2C_BUS_MAX;
	else
		edrv->i2c_bus = aml_lcd_i2c_bus_get_str(propdata);

	i = 0;
	propdata = (char *)fdt_getprop(dtaddr, parent_offset, "extern_gpio_names", NULL);
	if (propdata) {
		EXTPR("[%d]: find extern_gpio_names\n", edrv->index);
		p = propdata;
		while (i < LCD_EXTERN_GPIO_NUM_MAX) {
			if (i > 0)
				p += strlen(p) + 1;
			str = p;
			if (strlen(str) == 0)
				break;
			strlcpy(edrv->gpio_name[i], str, LCD_CPU_GPIO_NAME_MAX);
			if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
				EXTPR("[%d]: gpio[%d]=%s\n",
				      edrv->index, i, edrv->gpio_name[i]);
			}
			i++;
		}
	}
	if (i < LCD_EXTERN_GPIO_NUM_MAX)
		strcpy(edrv->gpio_name[i], "invalid");

	propdata = (char *)fdt_getprop(dtaddr, parent_offset, "i2c_gpio_off", NULL);
	if (!propdata) {
		edrv->i2c_sck_gpio = LCD_EXT_GPIO_INVALID;
		edrv->i2c_sck_gpio_off = 2;
		edrv->i2c_sda_gpio = LCD_EXT_GPIO_INVALID;
		edrv->i2c_sda_gpio_off = 2;
	} else {
		edrv->i2c_sck_gpio = be32_to_cpup((u32 *)propdata);
		edrv->i2c_sck_gpio_off = be32_to_cpup((((u32 *)propdata) + 1));
		edrv->i2c_sda_gpio = be32_to_cpup((((u32 *)propdata) + 2));
		edrv->i2c_sda_gpio_off = be32_to_cpup((((u32 *)propdata) + 3));
	}

	return 0;
}
#endif

static int lcd_extern_get_init_bsp(struct lcd_extern_driver_s *edrv)
{
	struct lcd_extern_common_s *ext_common;
	char (*ext_gpio)[LCD_CPU_GPIO_NAME_MAX];
	int i, j;

	ext_common = edrv->data->dft_conf[edrv->index]->ext_common;
	edrv->i2c_bus = ext_common->i2c_bus;

	i = 0;
	ext_gpio = edrv->data->dft_conf[edrv->index]->ext_common->ext_gpio;
	if (!ext_gpio) {
		EXTERR("[%d]: %s: ext_gpio is null\n", edrv->index, __func__);
		return -1;
	}
	while (i < LCD_EXTERN_GPIO_NUM_MAX) {
		if (strcmp(ext_gpio[i], "invalid") == 0)
			break;
		strlcpy(edrv->gpio_name[i], ext_gpio[i], LCD_CPU_GPIO_NAME_MAX);
		i++;
	}
	for (j = i; j < LCD_EXTERN_GPIO_NUM_MAX; j++)
		strcpy(edrv->gpio_name[j], "invalid");

	edrv->i2c_sck_gpio = ext_common->i2c_sck_gpio;
	edrv->i2c_sck_gpio_off = ext_common->i2c_sck_gpio_off;
	edrv->i2c_sda_gpio = ext_common->i2c_sda_gpio;
	edrv->i2c_sda_gpio_off = ext_common->i2c_sda_gpio_off;

	return 0;
}

static int lcd_extern_pinmux_load_from_bsp(struct lcd_extern_driver_s *edrv)
{
	struct lcd_pinmux_ctrl_s *pinmux;
	char propname[20];
	unsigned int i, j;
	int set_cnt = 0, clr_cnt = 0;

	if (!edrv->data)
		return -1;
	if (!edrv->data->dft_conf[edrv->index]) {
		EXTERR("[%d]: %s: dft_conf is NULL\n", edrv->index, __func__);
		return -1;
	}
	pinmux = edrv->data->dft_conf[edrv->index]->ext_common->ext_pinmux;
	if (!pinmux) {
		EXTERR("[%d]: %s: ext_pinmux is NULL\n", edrv->index, __func__);
		return -1;
	}

	sprintf(propname, "extern_on");
	for (i = 0; i < LCD_PINMX_MAX; i++) {
		if (!pinmux->name)
			break;
		if (strcmp(pinmux->name, "invalid") == 0)
			break;
		if (strcmp(pinmux->name, propname)) {
			for (j = 0; j < LCD_PINMUX_NUM; j++) {
				if (pinmux->pinmux_set[j][0] == LCD_PINMUX_END)
					break;
				edrv->pinmux_set[j][0] = pinmux->pinmux_set[j][0];
				edrv->pinmux_set[j][1] = pinmux->pinmux_set[j][1];
				set_cnt++;
			}
			for (j = 0; j < LCD_PINMUX_NUM; j++) {
				if (pinmux->pinmux_clr[j][0] == LCD_PINMUX_END)
					break;
				edrv->pinmux_clr[j][0] = pinmux->pinmux_clr[j][0];
				edrv->pinmux_clr[j][1] = pinmux->pinmux_clr[j][1];
				clr_cnt++;
			}
			break;
		}
		pinmux++;
	}
	if (set_cnt < LCD_PINMUX_NUM) {
		edrv->pinmux_set[set_cnt][0] = LCD_PINMUX_END;
		edrv->pinmux_set[set_cnt][1] = 0x0;
	}
	if (clr_cnt < LCD_PINMUX_NUM) {
		edrv->pinmux_clr[clr_cnt][0] = LCD_PINMUX_END;
		edrv->pinmux_clr[clr_cnt][1] = 0x0;
	}

	if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
		i = 0;
		while (i < LCD_PINMUX_NUM) {
			if (edrv->pinmux_set[i][0] == LCD_PINMUX_END)
				break;
			EXTPR("pinmux set: %d, 0x%08x\n",
			      edrv->pinmux_set[i][0],
			      edrv->pinmux_set[i][1]);
			i++;
		}
		i = 0;
		while (i < LCD_PINMUX_NUM) {
			if (edrv->pinmux_clr[i][0] == LCD_PINMUX_END)
				break;
			EXTPR("pinmux clr: %d, 0x%08x\n",
			      edrv->pinmux_clr[i][0],
			      edrv->pinmux_clr[i][1]);
			i++;
		}
	}

	return 0;
}

#if defined(CONFIG_AML_LCD_JSON) || defined(CONFIG_CMD_AML_MODEL)
static unsigned char *lcd_ext_pmu_bin_get(int index, int multi_flag, int multi_id, int *size)
{
#define MAX_STR_LEN 64
	char path_tag[2][MAX_STR_LEN];
	char *p_name, *p_path;
	int i, j;

	if (multi_flag) {
		snprintf(path_tag[0], MAX_STR_LEN, "TCON_EXT_B%d_%d_SPI_BIN_PATH", index, multi_id);
		snprintf(path_tag[1], MAX_STR_LEN, "TCON_EXT_B%d_%d_BIN_PATH", index, multi_id);
	} else {
		snprintf(path_tag[0], MAX_STR_LEN, "TCON_EXT_B%d_SPI_BIN_PATH", index);
		snprintf(path_tag[1], MAX_STR_LEN, "TCON_EXT_B%d_BIN_PATH", index);
	}

	p_name = ext_pmu_bins.name;
	p_path = ext_pmu_bins.path;
	for (i = 0; i < ext_pmu_bins.cnt; i++) {
		for (j = 0; j < 2; j++) {
			if (strcmp(path_tag[i], p_name) == 0)
				return model_read_file_to_buffer(p_path, size);
		}
		p_name += ext_pmu_bins.name_len;
		p_path += ext_pmu_bins.path_len;
	}

#undef MAX_STR_LEN
	return NULL;
}

static unsigned char *lcd_extern_data_init_load(unsigned int *nums, int num_cnt, int *init_cnt)
{
	unsigned char *init_data, *dest_buf = NULL;
	int n = 0, i = 0, k = 0, m = 0, offset_st = 0, bin_size = 0;
	int type, size, index;
	unsigned char next_type, multi_flag, multi_id;
	unsigned int temp;
	unsigned char *bin = NULL;

	init_data = (unsigned char *)malloc(LCD_EXTERN_INIT_ON_MAX);
	if (!init_data) {
		EXTERR("%s: malloc init_data buf failed\n", __func__);
		return NULL;
	}
	memset(init_data, 0, LCD_EXTERN_INIT_ON_MAX);

	while (i < num_cnt) {
		if (i + 2 > num_cnt ||
		    n + 2 > LCD_EXTERN_INIT_ON_MAX) {
			EXTERR("%s: init_data cnt err\n", __func__);
			goto lcd_extern_data_init_load_end;
		}
		type = nums[i];
		size = nums[i + 1];

		if (i + 2 + size > num_cnt ||
		    n + 2 + size > LCD_EXTERN_INIT_ON_MAX) {
			EXTERR("%s: init_data cnt err\n", __func__);
			goto lcd_extern_data_init_load_end;
		}
		if (type == LCD_EXT_CMD_TYPE_END) {
			init_data[n] = LCD_EXT_CMD_TYPE_END;
			init_data[n + 1] = 0;
			n += 2;
			break;
		}

		switch (type) {
		case LCD_EXT_CMD_TYPE_MULTI_CMD:
		case LCD_EXT_CMD_TYPE_MULTI_DFT_CMD:
			multi_flag = 1;
			multi_id = nums[i + 2];
			next_type = nums[i + 3];
			offset_st = 4;
			break;
		case LCD_EXT_CMD_TYPE_CMD_MULTI:
		case LCD_EXT_CMD_TYPE_CMD2_MULTI:
		case LCD_EXT_CMD_TYPE_CMD3_MULTI:
		case LCD_EXT_CMD_TYPE_CMD4_MULTI:
			multi_flag = 1;
			multi_id = nums[i + 2];
			next_type = ((nums[i + 3] << 4) | (type & 0xf));
			offset_st = 4;
			break;
		case LCD_EXT_CMD_TYPE_MULTI_LIST_UFR: //2byte frame rate
			if (size < 3) {
				EXTERR("%s: init_data multi_list ufr err\n", __func__);
				goto lcd_extern_data_init_load_end;
			}
			init_data[n + 0] = nums[i + 0];
			m = 0;
			for (k = 0; k < size; k += 3) {
				// id
				init_data[n + m + 2] = nums[i + k + 2];
				// fr min
				init_data[n + m + 3] = (nums[i + k + 3] >> 0) & 0xff;
				init_data[n + m + 4] = (nums[i + k + 3] >> 8) & 0xff;
				//fr max
				init_data[n + m + 5] = (nums[i + k + 4] >> 0) & 0xff;
				init_data[n + m + 6] = (nums[i + k + 4] >> 8) & 0xff;
				m += 5;
			}
			init_data[n + 1] = m;//new size
			goto ext_bin_to_data_ok;
		case LCD_EXT_CMD_TYPE_MULTI_LIST_FR:
			init_data[n + 0] = nums[i + 0];
			m = 0;
			for (k = 0; k < size; k += 3) {
				// id
				init_data[n + m + 2] = nums[i + k + 2];
				// fr min
				init_data[n + m + 3] = nums[i + k + 3] & 0xff;
				//fr max
				init_data[n + m + 4] = nums[i + k + 4] & 0xff;
				m += 3;
			}
			init_data[n + 1] = m;//new size
			goto ext_bin_to_data_ok;
		case LCD_EXT_CMD_TYPE_DELAY:
			temp = 0;
			for (k = 0; k < size; k++)
				temp += nums[i + 2 + k];
			init_data[n + 0] = nums[i + 0];
			init_data[n + 2] = (temp >> 0) & 0xff;
			init_data[n + 3] = (temp >> 8) & 0xff;
			init_data[n + 1] = 2;
			goto ext_bin_to_data_ok;
		case LCD_EXT_CMD_TYPE_WAIT_GPIO:
		case LCD_EXT_CMD_TYPE_GPIO:
			if (size < 3) {
				EXTERR("%s: init_data gpio err\n", __func__);
				goto lcd_extern_data_init_load_end;
			}
			init_data[n + 0] = nums[i + 0];//type
			init_data[n + 2] = nums[i + 2];//gpio id
			init_data[n + 3] = nums[i + 3];//gpio val
			init_data[n + 4] = (nums[i + 4] >> 0) & 0xff;//dly
			init_data[n + 5] = (nums[i + 4] >> 8) & 0xff;//dly
			init_data[n + 1] = 4;
			goto ext_bin_to_data_ok;
		default:
			multi_flag = 0;
			multi_id = 0xff;
			next_type = type;
			offset_st = 2;
			break;
		}

		if (multi_flag && size <= 3) {
			EXTPR("parse multi error size:%d\n", size);
			goto lcd_extern_data_init_load_end;
		}

		//case LCD_EXT_CMD_TYPE_CMD_BIN2:
		//case LCD_EXT_CMD_TYPE_CMD_BIN:
		//case LCD_EXT_CMD_TYPE_CMD_BIN_DATA:
		if ((next_type & 0xf0) == LCD_EXT_CMD_TYPE_CMD)
			goto ext_origin_data;

		index = next_type & 0xf;
		bin = lcd_ext_pmu_bin_get(index, multi_flag, multi_id, &bin_size);
		if (!bin) {
			EXTPR("%s: no pmu data bin find\n", __func__);
			goto ext_origin_data;
		}
						//normal  / multi
		init_data[n + 0] = nums[i + 0];	//type	  / type
		init_data[n + 1] = nums[i + 1];	//size	  / size
		if (size >= 1)
			init_data[n + 2] = nums[i + 2];//offset  / multi_id maybe
		if (size >= 2)
			init_data[n + 3] = nums[i + 3];//data	  / next_type maybe
		if (size >= 3)
			init_data[n + 4] = nums[i + 4];//data	  / offset maybe

		switch (next_type & 0xf0) {
		case LCD_EXT_CMD_TYPE_CMD_BIN_DATA: /* all data replace, reg_addr nonexistent */
			memcpy(&init_data[n + offset_st], bin, bin_size);
			if (multi_flag)
				init_data[n + 1] = bin_size + 2;
			else
				init_data[n + 1] = bin_size;
			break;
		case LCD_EXT_CMD_TYPE_CMD_BIN: /* data with reg_addr auto fill 0x0 */
			memcpy(&init_data[n + offset_st + 1], bin, bin_size);
			if (multi_flag)
				init_data[n + 1] = bin_size + 2 + 1;//multi_id sub_type
			else
				init_data[n + 1] = bin_size + 1; //offset
			break;
		case LCD_EXT_CMD_TYPE_CMD_BIN2: /* data with reg_addr, only replace i2c_data */
			if (multi_flag)
				memcpy(&init_data[n + 5], bin + nums[i + 4], size - 3);
			else
				memcpy(&init_data[n + 3], bin + nums[i + 2], size - 1);
			break;
		default:
			EXTPR("%s: error type:%x\n", __func__, next_type);
			goto ext_origin_data;
		}
		if (bin) {
			memset(bin, 0, bin_size);
			free(bin);
			bin = NULL;
		}
		goto ext_bin_to_data_ok;

ext_origin_data:
		for (k = 0; k < size; k++)
			init_data[n + k] = nums[i + k];

ext_bin_to_data_ok:
		i += size + 2;
		n += init_data[n + 1] + 2;
	}

	dest_buf = (unsigned char *)malloc(n);
	if (!dest_buf) {
		EXTERR("%s: malloc init_data buf failed\n", __func__);
		memset(init_data, 0, LCD_EXTERN_INIT_ON_MAX);
		free(init_data);
		return NULL;
	}
	memcpy(dest_buf, init_data, n);
	*init_cnt = n;

lcd_extern_data_init_load_end:
	memset(init_data, 0, LCD_EXTERN_INIT_ON_MAX);
	free(init_data);

	return dest_buf;
}
#endif

#ifdef CONFIG_OF_LIBFDT
static int lcd_extern_init_table_handle_dts(struct lcd_extern_driver_s *edrv,
					    struct lcd_extern_dev_s *edev,
					    char *dtaddr, int nodeoffset)
{
	struct lcd_extern_config_s *extconf = &edev->config;
	int len_on, len_off, init_max, init_buf_size, data_cnt;
	unsigned int *init_buf;
	char *init_on, *init_off;
	unsigned char *table;
	int i = 0;

	init_on = (char *)fdt_getprop(dtaddr, nodeoffset, "init_on", &len_on);
	if (!init_on) {
		EXTERR("%s: get init_on failed\n", extconf->name);
		return -1;
	}
	init_off = (char *)fdt_getprop(dtaddr, nodeoffset, "init_off", &len_off);
	if (!init_on) {
		EXTERR("%s: get init_off failed\n", extconf->name);
		return -1;
	}
	len_on /= 4;
	len_off /= 4;
	init_max = len_on >= len_off ? len_on : len_off;
	if (init_max <= 0)
		return 0;

	init_buf_size = init_max * sizeof(unsigned int);
	init_buf = (unsigned int *)malloc(init_buf_size);
	if (!init_buf) {
		EXTERR("%s: alloc memory error\n", __func__);
		return -1;
	}

	//init_on
	for (i = 0; i < len_on; i++)
		init_buf[i] = be32_to_cpup((((u32 *)init_on) + i));
	table = lcd_init_table_load_array("ext_init_on", extconf->cmd_size,
				init_buf, len_on, LCD_EXTERN_INIT_ON_MAX, &data_cnt);
	if (!table)
		goto lcd_extern_init_table_handle_dts_err;
	extconf->table_init_on = table;
	extconf->table_init_on_cnt = data_cnt;

	//init_off
	for (i = 0; i < len_off; i++)
		init_buf[i] = be32_to_cpup((((u32 *)init_off) + i));
	table = lcd_init_table_load_array("ext_ini_off", extconf->cmd_size,
				init_buf, len_off, LCD_EXTERN_INIT_OFF_MAX, &data_cnt);
	if (!table)
		goto lcd_extern_init_table_handle_dts_err;
	extconf->table_init_off = table;
	extconf->table_init_off_cnt = data_cnt;

	extconf->table_init_loaded = 1;

	memset(init_buf, 0, init_buf_size);
	free(init_buf);
	return 0;

lcd_extern_init_table_handle_dts_err:
	memset(init_buf, 0, init_buf_size);
	free(init_buf);
	return -1;
}

static int lcd_extern_get_config_dts(char *dtaddr, char *snode,
				     struct lcd_extern_driver_s *edrv,
				     struct lcd_extern_dev_s *edev)
{
	struct lcd_extern_config_s *extconf = &edev->config;
	int nodeoffset;
	char *propdata;
	const char *str;
	int ret = 0;

	extconf->table_init_loaded = 0;
	nodeoffset = lcd_extern_get_dts_child(dtaddr, snode, edev->dev_index);
	if (nodeoffset < 0)
		return -1;

	propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "index", NULL);
	if (!propdata) {
		extconf->index = LCD_EXTERN_INDEX_INVALID;
		EXTERR("get index failed, exit\n");
		return -1;
	}
	extconf->index = (unsigned char)(be32_to_cpup((u32 *)propdata));

	propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "extern_name", NULL);
	if (!propdata) {
		str = "invalid_name";
		strcpy(extconf->name, str);
		EXTERR("get extern_name failed\n");
	} else {
		memset(extconf->name, 0, LCD_EXTERN_NAME_LEN_MAX);
		strlcpy(extconf->name, propdata, LCD_EXTERN_NAME_LEN_MAX);
	}

	propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "status", NULL);
	if (!propdata) {
		EXTERR("get status failed, default to disabled\n");
		extconf->status = 0;
	} else {
		if (strncmp(propdata, "okay", 2) == 0)
			extconf->status = 1;
		else
			extconf->status = 0;
	}
	if (extconf->status == 0)
		return -1;

	propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "type", NULL);
	if (!propdata) {
		extconf->type = LCD_EXTERN_MAX;
		EXTERR("get type failed, exit\n");
		return -1;
	}
	extconf->type = be32_to_cpup((u32 *)propdata);

	EXTPR("[%d]: load dts config: dev[%d]: %s(%d), type: %d\n",
	      edrv->index, edev->dev_index, extconf->name, extconf->index, extconf->type);

	switch (extconf->type) {
	case LCD_EXTERN_I2C:
		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "i2c_address", NULL);
		if (!propdata) {
			EXTERR("%s: get i2c_address failed, exit\n", extconf->name);
			extconf->i2c_addr = 0xff;
			return -1;
		}
		extconf->i2c_addr = (unsigned char)(be32_to_cpup((u32 *)propdata));

		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL)
			EXTPR("%s: i2c_address=0x%02x\n", extconf->name, extconf->i2c_addr);

		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "i2c_address2", NULL);
		if (!propdata) {
			propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "i2c_second_address",
						       NULL);
			if (!propdata) {
				if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL)
					EXTPR("%s no i2c_address2 exist\n", extconf->name);
				extconf->i2c_addr2 = 0xff;
			} else {
				extconf->i2c_addr2 =
					(unsigned char)(be32_to_cpup((u32 *)propdata));
			}
		} else {
			extconf->i2c_addr2 = (unsigned char)(be32_to_cpup((u32 *)propdata));
		}
		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL)
			EXTPR("%s: i2c_address2=0x%02x\n",
			      extconf->name, extconf->i2c_addr2);
		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "i2c_address3", NULL);
		if (!propdata) {
			if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL)
				EXTPR("%s no i2c_address3 exist\n", extconf->name);
			extconf->i2c_addr3 = 0xff;
		} else {
			extconf->i2c_addr3 = (unsigned char)(be32_to_cpup((u32 *)propdata));
		}
		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL)
			EXTPR("%s: i2c_address3=0x%02x\n", extconf->name, extconf->i2c_addr3);
		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "i2c_address4", NULL);
		if (!propdata) {
			if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL)
				EXTPR("%s no i2c_address4 exist\n", extconf->name);
			extconf->i2c_addr4 = 0xff;
		} else {
			extconf->i2c_addr4 = (unsigned char)(be32_to_cpup((u32 *)propdata));
		}
		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL)
			EXTPR("%s: i2c_address4=0x%02x\n", extconf->name, extconf->i2c_addr4);

		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "cmd_size", NULL);
		if (!propdata) {
			EXTPR("%s: no cmd_size\n", extconf->name);
			extconf->cmd_size = 0;
		} else {
			extconf->cmd_size = (unsigned char)(be32_to_cpup((u32 *)propdata));
		}
		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL)
			EXTPR("%s: cmd_size=%d\n", extconf->name, extconf->cmd_size);
		if (extconf->cmd_size == 0)
			break;
		ret = lcd_extern_init_table_handle_dts(edrv, edev, dtaddr, nodeoffset);
		break;
	case LCD_EXTERN_SPI:
		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "gpio_spi_cs", NULL);
		if (!propdata) {
			EXTERR("%s: get gpio_spi_cs failed, exit\n", extconf->name);
			extconf->spi_gpio_cs = LCD_EXT_GPIO_INVALID;
			return -1;
		}
		extconf->spi_gpio_cs = (unsigned char)(be32_to_cpup((u32 *)propdata));

		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "gpio_spi_clk", NULL);
		if (!propdata) {
			EXTERR("%s: get gpio_spi_clk failed, exit\n", extconf->name);
			extconf->spi_gpio_clk = LCD_EXT_GPIO_INVALID;
			return -1;
		}
		extconf->spi_gpio_clk = (unsigned char)(be32_to_cpup((u32 *)propdata));

		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "gpio_spi_data", NULL);
		if (!propdata) {
			EXTERR("%s: get gpio_spi_data failed, exit\n", extconf->name);
			extconf->spi_gpio_data = LCD_EXT_GPIO_INVALID;
			return -1;
		}
		extconf->spi_gpio_data = (unsigned char)(be32_to_cpup((u32 *)propdata));

		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
			EXTPR("%s: gpio_spi cs=%d, clk=%d, data=%d\n",
			      extconf->name, extconf->spi_gpio_cs,
			      extconf->spi_gpio_clk, extconf->spi_gpio_data);
		}
		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "spi_clk_freq", NULL);
		if (!propdata) {
			EXTERR("%s: get spi_clk_freq failed, default to %dKHz\n",
			       extconf->name, LCD_EXT_SPI_CLK_FREQ_DFT);
			extconf->spi_clk_freq = LCD_EXT_SPI_CLK_FREQ_DFT;
		} else {
			extconf->spi_clk_freq = be32_to_cpup((u32 *)propdata);
		}

		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "spi_clk_pol", NULL);
		if (!propdata) {
			EXTERR("%s: get spi_clk_pol failed, default to 1\n", extconf->name);
			extconf->spi_clk_pol = 1;
		} else {
			extconf->spi_clk_pol = (unsigned char)(be32_to_cpup((u32 *)propdata));
		}
		if (lcd_debug_print_flag) {
			EXTPR("%s: spi clk=%dKHz, clk_pol=%d\n",
			      extconf->name, extconf->spi_clk_freq,
			      extconf->spi_clk_pol);
		}
		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "cmd_size", NULL);
		if (!propdata) {
			EXTPR("%s: no cmd_size\n", extconf->name);
			extconf->cmd_size = 0;
		} else {
			extconf->cmd_size = (unsigned char)(be32_to_cpup((u32 *)propdata));
		}
		if (lcd_debug_print_flag)
			EXTPR("%s: cmd_size=%d\n", extconf->name, extconf->cmd_size);
		if (extconf->cmd_size == 0)
			break;
		ret = lcd_extern_init_table_handle_dts(edrv, edev, dtaddr, nodeoffset);
		break;
	case LCD_EXTERN_MIPI:
		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "cmd_size", NULL);
		if (!propdata) {
			EXTPR("%s: no cmd_size\n", extconf->name);
			extconf->cmd_size = 0;
		} else {
			extconf->cmd_size = (unsigned char)(be32_to_cpup((u32 *)propdata));
		}
		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL)
			EXTPR("%s: cmd_size=%d\n", extconf->name, extconf->cmd_size);
		if (extconf->cmd_size != LCD_EXT_CMD_SIZE_DYNAMIC)
			break;
		ret = lcd_extern_init_table_handle_dts(edrv, edev, dtaddr, nodeoffset);
		break;
	case LCD_EXTERN_SIMPLE:
		propdata = (char *)fdt_getprop(dtaddr, nodeoffset, "cmd_size", NULL);
		if (!propdata) {
			EXTPR("%s: no cmd_size\n", extconf->name);
			extconf->cmd_size = 0;
		} else {
			extconf->cmd_size = (unsigned char)(be32_to_cpup((u32 *)propdata));
		}
		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL)
			EXTPR("%s: cmd_size=%d\n", extconf->name, extconf->cmd_size);
		if (extconf->cmd_size == 0)
			break;
		ret = lcd_extern_init_table_handle_dts(edrv, edev, dtaddr, nodeoffset);
		break;
	default:
		break;
	}

	return ret;
}
#endif

static int lcd_extern_get_config_bsp(struct lcd_extern_driver_s *edrv,
					  struct lcd_extern_dev_s *edev)
{
	struct lcd_dft_config_s *dft_conf;
	struct lcd_extern_config_s *ext_conf;
	int ret = 0, dev_index = edev->dev_index;

	EXTPR("[%d]: load dev config %d from bsp\n", edrv->index, dev_index);
	dft_conf = edrv->data->dft_conf[edrv->index];
	if (dev_index >= dft_conf->ext_common->ext_num) {
		EXTERR("[%d]: %s: %d invalid\n", edrv->index, __func__, dev_index);
		ret = -1;
	} else {
		if (dft_conf->ext_conf) {
			ext_conf = dft_conf->ext_conf + dev_index;
			memcpy(&edev->config, ext_conf, sizeof(*ext_conf));
		}
	}
	return ret;
}

#if defined(CONFIG_AML_LCD_JSON) || defined(CONFIG_CMD_AML_MODEL)
static struct num_str_s ext_type_name[] = {
	{LCD_EXTERN_I2C,    "LCD_EXTERN_I2C"},
	{LCD_EXTERN_SPI,    "LCD_EXTERN_SPI"},
	{LCD_EXTERN_MIPI,   "LCD_EXTERN_MIPI"},
	{LCD_EXTERN_MAX,    "LCD_EXTERN_MAX"},
};
#endif

/* config from json =============================================================================*/
#ifdef CONFIG_AML_LCD_JSON
__maybe_unused static int lcd_extern_init_table_check(unsigned char *table, int len)
{
	int i = 0, type = 0, size = 0;

	for (i = 0; i < len; i += size) {
		type = table[i];
		size = table[i + 1] + 2;//type + size
		if (i + size > len)
			return -1;
		if (type == LCD_EXT_CMD_TYPE_END)
			return 0;
	}
	return -1;
}

static int lcd_extern_get_config_json(struct lcd_extern_driver_s *edrv,
				      struct lcd_extern_dev_s *edev)
{
#define MAX_STR_LEN 64
	struct json_s *parent, *child, *data_json, *pmu_json, *json;
	const char *str = NULL, *dir_uboot;
	int cnt = 1, cnt_max, i = 0, n = 0, nums_size = 0, ret;
	unsigned int *nums = NULL;
	unsigned char *init_data = NULL;
	int init_bin_valid = 0;
	int size, index = edrv->index;
	char path[256], tag_name[MAX_STR_LEN];
	struct lcd_extern_config_s *cfg;
	unsigned char *vaddr, *p;
	struct json_parse_s *jsp = get_panel_jsp(edrv->index);

	if (!json_parse_ok(jsp)) {
		jsp = panel_json_parse(index);
		if (!json_parse_ok(jsp))
			return -1;
	}

	parent = json_path_to_node(jsp, jsp->root, "/lcd_ext_dev");
	if (!parent) {
		EXTERR("find /lcd_extern\n");
		return -1;
	}
	parent = json_get_array_child(jsp, parent, edev->dev_index);
	if (!parent) {
		EXTERR("find /lcd_ext_dev[%d]\n", edev->dev_index);
		return -1;
	}

	cfg = &edev->config;
	cfg->index = edev->dev_index;
	str = json_get_obj_str(jsp, parent, "name", "ext_default");
	strlcpy(cfg->name, str ? str : "ext_default", LCD_EXTERN_NAME_LEN_MAX);
	str = json_get_obj_str(jsp, parent, "type", NULL);
	cfg->type = strnum_get_num(str, ext_type_name, ARRAY_SIZE(ext_type_name), LCD_EXTERN_MAX);
	cfg->status = json_get_obj_u32(jsp, parent, "status", 0);

	switch (cfg->type) {
	case LCD_EXTERN_I2C:
		child = json_get_object_child(jsp, parent, "i2c_addr");
		cfg->i2c_addr = json_get_arr_u32(jsp, child, 0, LCD_EXT_I2C_ADDR_INVALID);
		cfg->i2c_addr2 = json_get_arr_u32(jsp, child, 1, LCD_EXT_I2C_ADDR_INVALID);
		cfg->i2c_addr3 = json_get_arr_u32(jsp, child, 2, LCD_EXT_I2C_ADDR_INVALID);
		cfg->i2c_addr4 = json_get_arr_u32(jsp, child, 3, LCD_EXT_I2C_ADDR_INVALID);
		cfg->cmd_size = LCD_EXT_CMD_SIZE_DYNAMIC;
		if (lcd_debug_print_flag)
			EXTPR("i2c_addr=[%x, %x, %x, %x]\n", cfg->i2c_addr, cfg->i2c_addr2,
			      cfg->i2c_addr3, cfg->i2c_addr4);
		break;
	case LCD_EXTERN_SPI:
		cfg->spi_gpio_cs    = json_get_obj_u32(jsp, parent, "gpio_cs_id", 0);
		cfg->spi_gpio_clk   = json_get_obj_u32(jsp, parent, "gpio_clk_id", 0);
		cfg->spi_gpio_data  = json_get_obj_u32(jsp, parent, "gpio_data_id", 0);
		cfg->spi_clk_pol    = json_get_obj_u32(jsp, parent, "clk_pol", 0);
		cfg->spi_clk_freq   = json_get_obj_u32(jsp, parent, "clk_freq", 0);
		//cfg->spi_delay_us   = json_get_obj_u32(jsp, parent, "interval", 10);
		if (lcd_debug_print_flag)
			EXTPR("spi cs=%d, clk=%d data=%d, pol=%d, freq=%d\n",
			      cfg->spi_gpio_cs, cfg->spi_gpio_clk, cfg->spi_gpio_data,
			      cfg->spi_clk_pol, cfg->spi_clk_freq);
		break;
	default:
		EXTERR("invalid type\n");
		return -1;
	}

	edev->config.table_init_loaded = 0;
	edev->config.table_init_on_cnt = 0;
	edev->config.table_init_on = NULL;
	edev->config.table_init_off_cnt = 0;
	edev->config.table_init_off = NULL;

/*-----------------------------------------------------------------------------------------------*/
	data_json = json_get_object_child(jsp, jsp->root, "tcon");
	pmu_json  = json_get_object_child(jsp, data_json, "pmu_data");
	dir_uboot = json_get_obj_str(jsp, data_json, "panel_dir_uboot", NULL);

	cnt = json_get_object_size(jsp, pmu_json);
	ext_pmu_bins.name = (char *)malloc(cnt * ext_pmu_bins.name_len);
	ext_pmu_bins.path = (char *)malloc(cnt *  ext_pmu_bins.path_len);
	memset(ext_pmu_bins.name, 0, cnt * ext_pmu_bins.name_len);
	memset(ext_pmu_bins.path, 0, cnt * ext_pmu_bins.path_len);
	for (i = 0; i < cnt; i++) {
		json = json_get_object_child_by_id(jsp, pmu_json, i);
		if (!json)
			break;

		snprintf(tag_name, MAX_STR_LEN, "%s", json_get_key(jsp, json));
		str = json_get_str(jsp, json);
		ret = path_name_compose(dir_uboot, str, path);
		if (ret)
			continue;
		strcpy(ext_pmu_bins.name + ext_pmu_bins.cnt * ext_pmu_bins.name_len, tag_name);
		strcpy(ext_pmu_bins.path + ext_pmu_bins.cnt * ext_pmu_bins.path_len, path);
		ext_pmu_bins.cnt++;
	}
	if (ext_pmu_bins.cnt)
		init_bin_valid = 1;

	str = json_get_obj_str(jsp, parent, "init_on", NULL);
	if (!str) {
		EXTPR("not find /lcd_extern[%d]/find init_on\n", edev->dev_index);
		return 0;
	}
	cnt_max = lcd_get_str_array_cnt(str);
	nums_size = cnt_max * sizeof(unsigned int);
	nums = (unsigned int *)malloc(nums_size);
	if (!nums) {
		EXTERR("malloc init_on buf failed\n");
		return -1;
	}

	memset(nums, 0, nums_size);
	cnt = lcd_trans_str_array(str, nums, cnt_max);
	if (init_bin_valid) {
		init_data = lcd_extern_data_init_load(nums, cnt, &n);
	} else {
		init_data = lcd_init_table_load_array("ext_init_off", LCD_EXT_CMD_SIZE_DYNAMIC,
						      nums, cnt, LCD_EXTERN_INIT_ON_MAX, &n);
	}
	if (!init_data) {
		EXTERR("[%d]: dev[%d]: init_on err\n", edrv->index, edev->dev_index);
		goto parse_init_err;
	}
	cfg->table_init_on_cnt = n;
	cfg->table_init_on = init_data;
/*-----------------------------------------------------------------------------------------------*/

	n = 0;
	str = json_get_obj_str(jsp, parent, "init_off", NULL);
	if (!str)
		goto parse_init_next;
	cnt_max = lcd_get_str_array_cnt(str);
	size = cnt_max * sizeof(unsigned int);
	if (size > nums_size) {
		if (nums) {
			memset(nums, 0, nums_size);
			free(nums);
		}
		nums_size = size;
		nums = NULL;
		nums = malloc(nums_size);
	}
	if (!nums) {
		EXTERR("malloc init_off buf failed\n");
		return -1;
	}

	cnt = lcd_trans_str_array(str, nums, cnt_max);
	init_data = lcd_init_table_load_array("ext_init_off", LCD_EXT_CMD_SIZE_DYNAMIC,
					  nums, cnt, LCD_EXTERN_INIT_OFF_MAX, &n);
	if (!init_data) {
		EXTERR("[%d]: dev[%d]: init_off err\n", edrv->index, edev->dev_index);
		goto parse_init_err;
	}
	cfg->table_init_off_cnt = n;
	cfg->table_init_off = init_data;

	cfg->table_init_loaded = 1;
	if (lcd_debug_print_flag & LCD_DBG_PR_BL_NORMAL) {
		EXTPR("init_on: (cnt=%d)\n", cfg->table_init_on_cnt);
		mem_dump(cfg->table_init_on, cfg->table_init_on_cnt);

		EXTPR("init off: (cnt=%d)\n", cfg->table_init_off_cnt);
		mem_dump(cfg->table_init_off, cfg->table_init_off_cnt);
	}

parse_init_next:
/* save for kernel use */
	if (init_bin_valid) {
		size = cfg->table_init_on_cnt + cfg->table_init_off_cnt + 8;
		sprintf(tag_name, "panel%d_ext%d_init_table", edrv->index, edev->dev_index);
		vaddr = (unsigned char *)malloc(size);
		if (vaddr) {
			p = vaddr;
			*(u32 *)(p + 0) = cfg->table_init_on_cnt;
			*(u32 *)(p + 4) = cfg->table_init_off_cnt;
			p += 8;
			memcpy(p, cfg->table_init_on, cfg->table_init_on_cnt);
			p += cfg->table_init_on_cnt;
			memcpy(p, cfg->table_init_off, cfg->table_init_off_cnt);
			panel_param_mem_put(vaddr, tag_name, size);
			memset(vaddr, 0, size);
			free(vaddr);
			vaddr = NULL;
		}
	}

	if (nums) {
		memset(nums, 0, nums_size);
		free(nums);
	}
	return 0;

parse_init_err:
	if (nums) {
		memset(nums, 0, nums_size);
		free(nums);
	}
	return -1;
#undef MAX_STR_LEN
}
#else
static inline int lcd_extern_get_config_json(struct lcd_extern_driver_s *edrv,
					     struct lcd_extern_dev_s *edev)
{
	return -1;
}
#endif

#ifdef CONFIG_CMD_AML_MODEL
static int lcd_extern_get_config_ini(struct lcd_extern_driver_s *edrv,
				     struct lcd_extern_dev_s *edev)
{
	void *inip, *psec, *sec_pmu;
	const char *str;
	char tag_name[64];
	unsigned int val, *init_buf = NULL;
	unsigned char *init_data;
	char *p_name, *p_path, *new_value;
	int init_len, buf_size, data_cnt, bin_cnt = 0;
	int init_cmd_valid = 1, init_bin_valid = 0;
	char str_info[64] = {'\0'};
	int str_info_len = 0, i, j, ret;

	inip = get_lcd_ini_parse_mem(edrv->index);
	if (!inip)
		return -1;

	psec = lcd_ini_get_section(inip, "lcd_ext_Attr");
	if (!psec) {
		EXTERR("[%d]: %s: not find lcd_ext_Attr\n", edrv->index, __func__);
		return -1;
	}

	str = lcd_ini_get_str(inip, psec, "ext_name", "null");
	strlcpy(edev->config.name, str, LCD_EXTERN_NAME_LEN_MAX);

	edev->config.index = lcd_ini_get_val(inip, psec, "ext_index", 0xff);

	str = lcd_ini_get_str(inip, psec, "ext_type", "null");
	edev->config.type = strnum_get_num(str, ext_type_name, ARRAY_SIZE(ext_type_name),
					   LCD_EXTERN_MAX);

	edev->config.status = lcd_ini_get_val(inip, psec, "ext_status", 0);

	if (edev->config.status == 0) {
		if (lcd_debug_print_flag & LCD_DBG_PR_NORMAL) {
			EXTPR("[%d]: dev[%d]: %s(%d) is disabled\n",
				edrv->index, edev->dev_index,
				edev->config.name, edev->config.index);
		}
		return -1;
	}

	switch (edev->config.type) {
	case LCD_EXTERN_I2C:
		edev->config.i2c_addr =
			lcd_ini_get_val(inip, psec, "value_0", LCD_EXT_I2C_ADDR_INVALID);
		edev->config.i2c_addr2 =
			lcd_ini_get_val(inip, psec, "value_1", LCD_EXT_I2C_ADDR_INVALID);
		edev->config.i2c_addr3 =
			lcd_ini_get_val(inip, psec, "value_4", LCD_EXT_I2C_ADDR_INVALID);
		edev->config.i2c_addr4 =
			lcd_ini_get_val(inip, psec, "value_5", LCD_EXT_I2C_ADDR_INVALID);
		edev->config.cmd_size = lcd_ini_get_val(inip, psec, "value_3", 0);

		str_info_len += sprintf(str_info + str_info_len, "i2c_addr=[%x, %x, %x, %x]",
					edev->config.i2c_addr, edev->config.i2c_addr2,
					edev->config.i2c_addr3, edev->config.i2c_addr4);
		if (edev->config.cmd_size == 0)
			init_cmd_valid = 0;
		break;
	case LCD_EXTERN_SPI:
		edev->config.spi_gpio_cs    = lcd_ini_get_val(inip, psec, "value_0", 0xff);
		edev->config.spi_gpio_clk   = lcd_ini_get_val(inip, psec, "value_1", 0xff);
		edev->config.spi_gpio_data  = lcd_ini_get_val(inip, psec, "value_2", 0xff);
		val = lcd_ini_get_val(inip, psec, "value_4", 0);
		edev->config.spi_clk_freq =
			(val << 8 | (lcd_ini_get_val(inip, psec, "value_3", 0)));
		edev->config.spi_clk_pol    = lcd_ini_get_val(inip, psec, "value_5", 1);
		edev->config.cmd_size = lcd_ini_get_val(inip, psec, "value_6", 0);

		str_info_len += sprintf(str_info + str_info_len, "spi clk_freq=%d, clk_pol=%d",
					edev->config.spi_clk_freq, edev->config.spi_clk_pol);
		if (edev->config.cmd_size == 0)
			init_cmd_valid = 0;
		break;
	case LCD_EXTERN_MIPI:
		edev->config.cmd_size = lcd_ini_get_val(inip, psec, "value_9", 0);
		if (edev->config.cmd_size != LCD_EXT_CMD_SIZE_DYNAMIC)
			init_cmd_valid = 0;
		break;
	case LCD_EXTERN_SIMPLE:
		edev->config.cmd_size = lcd_ini_get_val(inip, psec, "value_9", 0);
		if (edev->config.cmd_size == 0)
			init_cmd_valid = 0;
		break;
	default:
		EXTERR("invalid type\n");
		return -1;
	}

	EXTPR("[%d]: load ini config: dev[%d]: %s(%d), type: %d, cmd_size: %d, %s\n",
		edrv->index, edev->dev_index, edev->config.name, edev->config.index,
		edev->config.type, edev->config.cmd_size, str_info);

	edev->config.table_init_loaded = 0;
	edev->config.table_init_on_cnt = 0;
	edev->config.table_init_on = NULL;
	edev->config.table_init_off_cnt = 0;
	edev->config.table_init_off = NULL;
	if (init_cmd_valid == 0)
		return 0;

	//detect ext_pmu_bin
	if (edev->config.cmd_size != LCD_EXT_CMD_SIZE_DYNAMIC)
		goto lcd_extern_get_config_ini_init_cmd;
	sec_pmu = lcd_ini_get_section(inip, "tcon_Path");
	if (!sec_pmu)
		goto lcd_extern_get_config_ini_init_cmd;

	for (i = 0; i < 4; i++) {
		snprintf(tag_name, 64, "TCON_EXT_B%d_BIN_PATH", i);
		str = lcd_ini_get_str(inip, sec_pmu, str, NULL);
		if (!str) { //multi_bin
			for (j = 0; j < 10; j++) {
				snprintf(tag_name, 64, "TCON_EXT_B%d_%d_BIN_PATH", i, j);
				str = lcd_ini_get_str(inip, sec_pmu, str, NULL);
				if (!str)
					break;
				bin_cnt++;
			}
		} else { //single bin
			bin_cnt++;
		}
	}

	ext_pmu_bins.cnt = bin_cnt;
	ext_pmu_bins.name = (char *)malloc(bin_cnt * ext_pmu_bins.name_len);
	ext_pmu_bins.path = (char *)malloc(bin_cnt *  ext_pmu_bins.path_len);
	memset(ext_pmu_bins.name, 0, bin_cnt * ext_pmu_bins.name_len);
	memset(ext_pmu_bins.path, 0, bin_cnt * ext_pmu_bins.path_len);

	p_name = ext_pmu_bins.name;
	p_path = ext_pmu_bins.path;
	for (i = 0; i < 4; i++) {
		snprintf(tag_name, 64, "TCON_EXT_B%d_BIN_PATH", i);
		str = lcd_ini_get_str(inip, sec_pmu, str, NULL);
		if (!str) { //multi_bin
			for (j = 0; j < 10; j++) {
				snprintf(tag_name, 64, "TCON_EXT_B%d_%d_BIN_PATH", i, j);
				str = lcd_ini_get_str(inip, sec_pmu, str, NULL);
				if (!str)
					break;
				strlcpy(p_name, tag_name, 64);
				strlcpy(p_path, str, 256);
				p_name += ext_pmu_bins.name_len;
				p_path += ext_pmu_bins.path_len;
			}
		} else { //single bin
			strlcpy(p_name, tag_name, 64);
			strlcpy(p_path, str, 256);
			p_name += ext_pmu_bins.name_len;
			p_path += ext_pmu_bins.path_len;
		}
	}
	if (ext_pmu_bins.cnt)
		init_bin_valid = 1;

lcd_extern_get_config_ini_init_cmd:
	init_len = lcd_ini_get_array_cnt(inip, psec, "init_on");
	if (init_len < 0) {
		EXTPR("[%d]: dev[%d] not find init_on\n", edrv->index, edev->dev_index);
		return 0;
	}
	buf_size = init_len * sizeof(unsigned int);
	init_buf = malloc(buf_size);
	if (!init_buf) {
		EXTERR("malloc init_on buf failed\n");
		return -1;
	}
	memset(init_buf, 0, buf_size);
	data_cnt = lcd_ini_get_array(inip, psec, "init_on", init_buf, init_len);
	if (init_bin_valid) {
		init_data = lcd_extern_data_init_load(init_buf, data_cnt, &init_len);
	} else {
		init_data = lcd_init_table_load_array("ext_init_off", edev->config.cmd_size,
						      init_buf, data_cnt,
						      LCD_EXTERN_INIT_ON_MAX, &init_len);
	}
	if (!init_data) {
		EXTERR("[%d]: dev[%d]: init_on err\n", edrv->index, edev->dev_index);
		goto lcd_extern_get_config_ini_init_err;
	}
	edev->config.table_init_on_cnt = init_len;
	edev->config.table_init_on = init_data;
	memset(init_buf, 0, buf_size);
	free(init_buf);

	init_len = lcd_ini_get_array_cnt(inip, psec, "init_off");
	if (init_len < 0) {
		EXTPR("[%d]: dev[%d] not find init_off\n", edrv->index, edev->dev_index);
		return -1;
	}
	buf_size = init_len * sizeof(unsigned int);
	init_buf = malloc(buf_size);
	if (!init_buf) {
		EXTERR("malloc init_off buf failed\n");
		return -1;
	}
	memset(init_buf, 0, buf_size);
	data_cnt = lcd_ini_get_array(inip, psec, "init_off", init_buf, init_len);
	init_data = lcd_init_table_load_array("ext_init_off", edev->config.cmd_size,
					      init_buf, data_cnt,
					      LCD_EXTERN_INIT_OFF_MAX, &init_len);
	if (!init_data) {
		EXTERR("[%d]: dev[%d]: init_off err\n", edrv->index, edev->dev_index);
		goto lcd_extern_get_config_ini_init_err;
	}
	edev->config.table_init_off_cnt = init_len;
	edev->config.table_init_off = init_data;
	memset(init_buf, 0, buf_size);
	free(init_buf);

	edev->config.table_init_loaded = 1;
	/* update for ini parser */
	if (init_bin_valid) {
		buf_size = edev->config.table_init_on_cnt * 5 + 16;
		new_value = (char *)malloc(buf_size);
		if (new_value) {
			memset(new_value, 0, buf_size);
			j = 0;
			for (i = 0; i < edev->config.table_init_on_cnt; i++) {
				j += snprintf(new_value + j, (buf_size - j - 1),
					      "0x%02x,", edev->config.table_init_on[i]);
			}
			ret = lcd_ini_set_exist_single_key(inip, psec, "init_on", new_value);
			if (ret) {
				EXTERR("[%d]: dev[%d]: init_on update ini parser failed\n",
				       edrv->index, edev->dev_index);
			}
			memset(new_value, 0, buf_size);
			free(new_value);
		}
	}

	return 0;

lcd_extern_get_config_ini_init_err:
	memset(init_buf, 0, buf_size);
	free(init_buf);
	return -1;
}
#else
static inline int lcd_extern_get_config_ini(struct lcd_extern_driver_s *edrv,
					    struct lcd_extern_dev_s *edev)
{
	return -1;
}
#endif

static int lcd_extern_dt_valid(char *dt_addr, int index)
{
#ifdef CONFIG_OF_LIBFDT
	int parent_offset;
	char str[16];
	char *propdata;

	if (index == 0)
		sprintf(str, "/lcd_extern");
	else
		sprintf(str, "/lcd_extern%d", index);

	parent_offset = fdt_path_offset(dt_addr, str);
	if (!parent_offset)
		return -1;
	/* check lcd status enable or not */
	propdata = (char *)fdt_getprop(dt_addr, parent_offset, "status", NULL);
	if (propdata && strncmp(propdata, "okay", 2) == 0)
		return 1;

	LCDERR("[%d]: extern disabled\n", index);
#endif
	return 0;
}

static int lcd_ext_check_config_load(struct lcd_extern_driver_s *edrv)
{
	int ret = 0, dt_sta;

	dt_sta = lcd_extern_dt_valid(lcd_get_dt_addr(), edrv->index);
	edrv->config_load = lcd_panel_config_load_detect(edrv->index, dt_sta, __func__);
	if (edrv->config_load == LCD_CONFIG_NONE || edrv->config_load == LCD_CONFIG_ERR)
		return -1;

	return ret;
}

static int lcd_extern_dev_probe(struct lcd_extern_driver_s *edrv, int n, int dev_index)
{
	struct lcd_extern_dev_s *edev;
	unsigned char file_type = PANEL_FILE_INVILD;
	char skey[15], snode[15];
	int ret = 0;

	if (!edrv->dev[n]) {
		edrv->dev[n] = (struct lcd_extern_dev_s *)malloc(sizeof(struct lcd_extern_dev_s));
		if (!edrv->dev[n]) {
			EXTERR("[%d]: %s: Not enough memory\n", edrv->index, __func__);
			return -1;
		}
	}
	edev = edrv->dev[n];
	memset(edev, 0, sizeof(struct lcd_extern_dev_s));
	edev->dev_index = dev_index;

	if (edrv->index == 0) {
		sprintf(snode, "/lcd_extern");
		sprintf(skey, "lcd_extern");
	} else {
		sprintf(snode, "/lcd%d_extern", edrv->index);
		sprintf(skey, "lcd%d_extern", edrv->index);
	}

	switch (edrv->config_load) {
	case LCD_CONFIG_FILE:
		file_type = get_lcd_panel_file_type(edrv->index);
		if (file_type == PANEL_FILE_JSON)
			ret = lcd_extern_get_config_json(edrv, edev);
		else if (file_type == PANEL_FILE_INI)
			ret = lcd_extern_get_config_ini(edrv, edev);
		else
			ret = -1;
		break;
	case LCD_CONFIG_DTS:
		ret = lcd_extern_get_config_dts(lcd_get_dt_addr(), snode, edrv, edev);
		break;
	case LCD_CONFIG_BSP:
		ret = lcd_extern_get_config_bsp(edrv, edev);
		break;
	default:
		ret = -1;
		break;
	}

	EXTPR("[%d]: %s: %s(%d) ok\n",
	      edrv->index, __func__, edev->config.name, dev_index);
	return ret;
}

int lcd_extern_load_config(struct lcd_extern_driver_s *edrv, char *dtaddr, int load_id,
			   int *ext_index_lut)
{
	int dev_index;
	int ret = 0, i;

	if (load_id != LCD_CONFIG_BSP)
		ret = lcd_extern_get_init_dts(dtaddr, edrv);
	else
		ret = lcd_extern_get_init_bsp(edrv);
	if (ret)
		return -1;

	if (lcd_ext_check_config_load(edrv))
		return -1;

	if (0)
		lcd_extern_pinmux_load_from_bsp(edrv);

	for (i = 0; i < edrv->dev_cnt; i++) {
		dev_index = ext_index_lut[i];
		ret = lcd_extern_dev_probe(edrv, i, dev_index);
		if (ret)
			return -1;
	}

	return 0;
}
