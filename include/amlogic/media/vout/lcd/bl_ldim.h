/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#ifndef INC_AML_BL_LDIM_H
#define INC_AML_BL_LDIM_H

#include <linux/list.h>
#include <amlogic/media/vout/lcd/aml_lcd.h>
#include <spi.h>

#define LD_DATA_MIN      10
#define LDIM_DATA_MAX    0xfff
#define LDIM_DATA_MIN    0x7f

struct aml_ldim_driver_s;

enum ldim_dev_type_e {
	LDIM_DEV_TYPE_NORMAL = 0,
	LDIM_DEV_TYPE_SPI,
	LDIM_DEV_TYPE_I2C,
	LDIM_DEV_TYPE_ABCON,
	LDIM_DEV_TYPE_MAX,
};

struct ldim_config_s {
	unsigned char row;
	unsigned char col;
	unsigned char dev_index;
};

#define LDIM_SPI_NAME_MAX    30
struct ldim_spi_dev_info_s {
	char modalias[20];
	char spi_name[LDIM_SPI_NAME_MAX];
	int mode;
	int max_speed_hz;
	int spi_dev_num;
	int bus_num[3];
	int chip_select[3];
	int wordlen;

	struct spi_slave *spi[3];
};

#define LDIM_DEV_NAME_MAX    30
#define LDIM_INIT_ON_MAX     1000
#define LDIM_INIT_OFF_MAX    24
struct ldim_dev_driver_s {
	unsigned char index;
	char name[LDIM_DEV_NAME_MAX];
	char pinmux_name[LDIM_DEV_NAME_MAX];
	char gpio_name[BL_GPIO_NUM_MAX][LCD_CPU_GPIO_NAME_MAX];
	unsigned char key_valid;
	unsigned char config_load;
	unsigned char type;
	unsigned char probe_flag;
	struct udevice *udev;

	int use_ctrl_cs;/*1:ctrl-cs, 0:gpio-cs*/
	int cs2clk_delay;
	int clk2cs_delay;
	int en_gpio;
	int en_gpio_on;
	int en_gpio_off;
	int lamp_err_gpio;
	unsigned char fault_check;
	unsigned char write_check;
	unsigned char pinmux_flag;
	unsigned char chip_cnt;

	unsigned int bl_row;
	unsigned int bl_col;
	unsigned int dim_min;
	unsigned int dim_max;
	unsigned int zone_num;
	unsigned short *bl_mapping;
	unsigned int mcu_header;
	unsigned int mcu_dim;

	unsigned char pkt_type;
	unsigned char header_cnt;
	unsigned char *header_data;
	unsigned char extend_cnt;
	unsigned char *extend_data;
	unsigned char adim_width;
	unsigned char pdim_width;
	unsigned short adim;
	unsigned short pdim;
	unsigned char datamapping_en;
	unsigned char uboot_ld_en;

	unsigned char init_loaded;
	unsigned char cmd_size;
	unsigned char *init_on;
	unsigned char *init_off;
	unsigned int init_on_cnt;
	unsigned int init_off_cnt;

	unsigned int hw_on_delay;
	unsigned int hw_off_delay;

	unsigned int *custom_params;
	unsigned int custom_params_cnt;

	struct bl_pwm_config_s ldim_pwm_config;
	struct bl_pwm_config_s analog_pwm_config;
	struct ldim_spi_dev_info_s spi_info;

	void (*dim_range_update)(struct ldim_dev_driver_s *dev_drv);
	int (*pinmux_ctrl)(struct ldim_dev_driver_s *dev_drv, int status);
	int (*reg_write)(struct ldim_dev_driver_s *dev_drv, unsigned char chip_id,
			 unsigned char reg, unsigned char *buf, unsigned int len);
	int (*reg_read)(struct ldim_dev_driver_s *dev_drv, unsigned char chip_id,
			unsigned char reg, unsigned char *buf, unsigned int len);
	void (*config_print)(struct ldim_dev_driver_s *dev_drv);

	int (*power_on)(struct aml_ldim_driver_s *ldim_drv);
	int (*power_off)(struct aml_ldim_driver_s *ldim_drv);
	int (*dev_smr)(struct aml_ldim_driver_s *ldim_drv,
		       unsigned short *buf, unsigned int len);
};

/*******global API******/
struct aml_ldim_driver_s {
	int valid_flag;
	int ldim_on_flag;

	unsigned int data_min;
	unsigned int data_max;
	unsigned int brightness_level;
	unsigned int litgain;

	struct aml_lcd_data_s *data;
	struct ldim_config_s config;
	struct ldim_dev_driver_s *dev_drv;
	unsigned short *bl_matrix;

	int (*power_on)(struct aml_ldim_driver_s *ldim_drv);
	int (*power_off)(struct aml_ldim_driver_s *ldim_drv);
	int (*set_level)(struct aml_ldim_driver_s *ldim_drv, unsigned int level);
	void (*config_print)(struct aml_ldim_driver_s *ldim_drv);
};

struct aml_ldim_driver_s *aml_ldim_get_driver(void);

int aml_ldim_probe(struct aml_bl_drv_s *bdrv, char *dt_addr, int child_offset,
		unsigned char *key_buf, int config_load);

#endif /* INC_AML_BL_LDIM_H */
