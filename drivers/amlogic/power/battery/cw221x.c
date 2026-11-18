// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2026 Amlogic, Inc & Cellwise Incorporated.
 *
 * CW2217 battery fuel gauge ic bringup driver for u-boot,
 * port from kernel common_drivers/drivers/power/battery/cw221x.c
 */

#include <stdio.h>
#include <errno.h>
#include <dm.h>
#include <dm/ofnode.h>
#include <i2c.h>
#include <linux/delay.h>
#include <linux/string.h>
#include <amlogic/aml_gauge.h>

#define I2C_GAUGE_BUS_NUM	3
#define I2C_GAUGE_ADDR		0x64
#define I2C_GAUGE_ADDR_LEN	1

#define REG_CHIP_ID		0x00
#define REG_VCELL_H		0x02
#define REG_SOC_INT		0x04
#define REG_TEMP		0x06
#define REG_MODE_CONFIG		0x08
#define REG_GPIO_CONFIG		0x0A
#define REG_SOC_ALERT		0x0B
#define REG_CURRENT_H		0x0E
#define REG_CYCLE_H		0xA4
#define REG_SOH			0xA6
#define REG_IC_STATE		0xA7
#define REG_FW_VERSION		0xAB
#define REG_BAT_PROFILE		0x10

#define CW221X_MODE_RESTART	0x30
#define CW221X_MODE_ACTIVE	0x00
#define CW221X_MODE_SLEEP	0xF0
#define CW221X_UPDATE_FLG	0x80
#define IC_VCHIP_ID		0xA0
#define IC_READY_MARK		0x0C

#define GPIO_SOC_IRQ_VALUE	0x0
#define SIZE_OF_PROFILE		80
#define USER_RSENSE		10000 /* 10mohm rsense * 1000 */

#define CW_SLEEP_10MS		10
#define CW_SLEEP_20MS		20
#define CW_UI_FULL		100
#define COMPLEMENT_CODE_U16	0x8000
#define CW_SLEEP_100MS		100
#define CW_SLEEP_200MS		200
#define CW_SLEEP_COUNTS		50
#define CW_TRUE			1
#define CW_RETRY_COUNT		3
#define CW_VOL_UNIT		1000
#define CW_CUR_UNIT		1000

#define CW221X_NOT_ACTIVE	1
#define CW221X_PROFILE_NOT_READY	2
#define CW221X_PROFILE_NEED_UPDATE	3

#define CW2215_MARK		0x80
#define CW2217_MARK		0x40
#define CW2218_MARK		0x00

#define CWFG_LOG "[BATTERY] "

static const unsigned char config_profile_default[SIZE_OF_PROFILE] = {
	0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xD5, 0xC3, 0xC1, 0xBE, 0xA9, 0x9E, 0xE2, 0xD3,
	0xD0, 0xC1, 0xA4, 0x86, 0x6F, 0x53, 0x47, 0x3E,
	0x34, 0x2D, 0x26, 0x75, 0x6D, 0xD3, 0x07, 0xFF,
	0xD3, 0x6B, 0x4D, 0x88, 0xBD, 0xD7, 0xCB, 0xAF,
	0xB4, 0xC6, 0xCD, 0xCF, 0xCC, 0xBF, 0xAA, 0xA4,
	0xA9, 0xB5, 0xC0, 0xC7, 0xD4, 0xD4, 0xC7, 0x71,
	0x20, 0x00, 0xAB, 0x10, 0x00, 0xB0, 0x4E, 0x00,
	0x00, 0x00, 0x64, 0xE5, 0xD3, 0x39, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xB1,
};

static unsigned char config_profile_info[SIZE_OF_PROFILE];

struct cw_battery {
	struct udevice *dev;

	int chip_id;
	int voltage;
	int ic_soc_h;
	int ic_soc_l;
	int ui_soc;
	int temp;
	long cw_current;
	int cycle;
	int soh;
	int fw_version;
};

static struct cw_battery cw_bat_data;

/* find the cw221x node on the gauge i2c bus by chip address */
static ofnode cw_get_gauge_node(void)
{
	struct udevice *bus;
	ofnode node;

	if (uclass_get_device_by_seq(UCLASS_I2C, I2C_GAUGE_BUS_NUM, &bus))
		return ofnode_null();

	ofnode_for_each_subnode(node, dev_ofnode(bus)) {
		u32 reg;
		if (!ofnode_device_is_compatible(node, "cellwise,cw2217")) {
			printf(CWFG_LOG "dts node no compatible.\n");
			continue;
		}
		if (!ofnode_read_u32(node, "reg", &reg) && reg == I2C_GAUGE_ADDR)
			return node;
	}

	return ofnode_null();
}

/*
 * load battery profile from dts property "cellwise,battery-profile",
 * fall back to the driver default profile when dts has no valid one.
 */
static void cw_load_profile(void)
{
	const void *profile;
	int len = 0;
	ofnode node;

	memcpy(config_profile_info, config_profile_default, SIZE_OF_PROFILE);

	node = cw_get_gauge_node();
	if (!ofnode_valid(node)) {
		printf(CWFG_LOG "no gauge node in dts, use default profile\n");
		return;
	}

	profile = ofnode_get_property(node, "cellwise,battery-profile", &len);
	if (!profile || len != SIZE_OF_PROFILE) {
		printf(CWFG_LOG "no valid battery profile in dts, use default\n");
		return;
	}

	memcpy(config_profile_info, profile, SIZE_OF_PROFILE);
	printf(CWFG_LOG "load battery profile from dts\n");
}

/* CW221X iic read function, double read for data consistency */
static int cw_read(struct udevice *dev, unsigned char reg, unsigned char buf[])
{
	int ret;
	unsigned char buf1 = 0, buf2 = 0;

	ret = dm_i2c_read(dev, reg, &buf1, 1);
	if (ret < 0) {
		printf(CWFG_LOG "cw r IIC error %d\n", ret);
		return ret;
	}

	udelay(4);
	ret = dm_i2c_read(dev, reg, &buf2, 1);
	if (ret) {
		printf(CWFG_LOG "cw r IIC error2 %d\n", ret);
		return ret;
	}

	if (buf1 != buf2) {
		udelay(4);
		ret = dm_i2c_read(dev, reg, &buf2, 1);
		if (ret) {
			printf(CWFG_LOG "cw r IIC error3 %d\n", ret);
			return ret;
		}
	}
	buf[0] = buf2;

	return 0;
}

/* CW221X iic write function */
static int cw_write(struct udevice *dev, unsigned char reg, unsigned char const buf[])
{
	int ret;

	ret = dm_i2c_write(dev, reg, &buf[0], 1);
	if (ret)
		printf(CWFG_LOG "cw w IIC error %d\n", ret);

	return ret;
}

/* CW221X iic read word function */
static int cw_read_word(struct udevice *dev, unsigned char reg, unsigned char buf[])
{
	int ret;
	unsigned char reg_val[2] = { 0, 0 };
	unsigned int temp_val_buff;
	unsigned int temp_val_second;

	ret = dm_i2c_read(dev, reg, reg_val, 2);
	if (ret) {
		printf(CWFG_LOG "IIC error1 %d\n", ret);
		return ret;
	}
	temp_val_buff = (reg_val[0] << 8) + reg_val[1];

	udelay(4);
	ret = dm_i2c_read(dev, reg, reg_val, 2);
	if (ret) {
		printf(CWFG_LOG "IIC error2 %d\n", ret);
		return ret;
	}
	temp_val_second = (reg_val[0] << 8) + reg_val[1];

	if (temp_val_buff != temp_val_second) {
		udelay(4);
		ret = dm_i2c_read(dev, reg, reg_val, 2);
		if (ret) {
			printf(CWFG_LOG "IIC cw r word error3 %d\n", ret);
			return ret;
		}
	}

	buf[0] = reg_val[0];
	buf[1] = reg_val[1];

	return 0;
}

/* CW221X iic write profile function */
static int cw_write_profile(struct udevice *dev, unsigned char const buf[])
{
	int ret;
	int i;

	for (i = 0; i < SIZE_OF_PROFILE; i++) {
		ret = cw_write(dev, REG_BAT_PROFILE + i, &buf[i]);
		if (ret)
			return ret;
	}

	return 0;
}

/*
 * CW221X Active function
 * To power up the IC, the host needs to write 0x30 to exit shutdown
 * mode, and then write 0x00 to restart the gauge to enter active mode.
 */
static int cw221X_active(struct cw_battery *cw_bat)
{
	int ret;
	unsigned char reg_val = CW221X_MODE_RESTART;

	ret = cw_write(cw_bat->dev, REG_MODE_CONFIG, &reg_val);
	if (ret)
		return ret;
	mdelay(CW_SLEEP_20MS); /* Here delay must >= 20 ms */

	reg_val = CW221X_MODE_ACTIVE;
	ret = cw_write(cw_bat->dev, REG_MODE_CONFIG, &reg_val);
	if (ret)
		return ret;
	mdelay(CW_SLEEP_10MS);

	return 0;
}

/*
 * CW221X Sleep function, write 0xF0, 0x30 in sequence to
 * REG_MODE_CONFIG to enter sleep mode.
 */
static int cw221X_sleep(struct cw_battery *cw_bat)
{
	int ret;
	unsigned char reg_val = CW221X_MODE_RESTART;

	ret = cw_write(cw_bat->dev, REG_MODE_CONFIG, &reg_val);
	if (ret)
		return ret;
	mdelay(CW_SLEEP_20MS); /* Here delay must >= 20 ms */

	reg_val = CW221X_MODE_SLEEP;
	ret = cw_write(cw_bat->dev, REG_MODE_CONFIG, &reg_val);
	if (ret)
		return ret;
	mdelay(CW_SLEEP_10MS);

	return 0;
}

/*
 * The 0x00 register is an UNSIGNED 8bit read-only register.
 * Its value is fixed to 0xA0 in shutdown mode and active mode.
 */
static int cw_get_chip_id(struct cw_battery *cw_bat)
{
	int ret;
	unsigned char reg_val;

	ret = cw_read(cw_bat->dev, REG_CHIP_ID, &reg_val);
	if (ret)
		return ret;

	cw_bat->chip_id = reg_val; /* This value must be 0xA0! */

	return 0;
}

/*
 * The VCELL register(0x02 0x03) is an UNSIGNED 14bit read-only register,
 * the voltage resolution is 312.5uV.
 */
static int cw_get_voltage(struct cw_battery *cw_bat)
{
	int ret;
	unsigned char reg_val[2] = { 0, 0 };
	unsigned int voltage;

	ret = cw_read_word(cw_bat->dev, REG_VCELL_H, reg_val);
	if (ret)
		return ret;
	voltage = (reg_val[0] << 8) + reg_val[1];
	voltage = voltage * 5 / 16;
	cw_bat->voltage = voltage;

	return 0;
}

/*
 * The SOC register(0x04 0x05) is an UNSIGNED 16bit read-only register,
 * the high byte(0x04) contains the SOC in 1% unit, the low byte(0x05)
 * provides more accurate fractional part of the SOC and its LSB is (1/256) %.
 */
static int cw_get_capacity(struct cw_battery *cw_bat)
{
	int ret;
	unsigned char reg_val[2] = { 0, 0 };
	int ui_100 = CW_UI_FULL;
	int soc_h;
	int soc_l;
	int ui_soc;

	ret = cw_read_word(cw_bat->dev, REG_SOC_INT, reg_val);
	if (ret)
		return ret;
	soc_h = reg_val[0];
	soc_l = reg_val[1];
	ui_soc = ((soc_h * 256 + soc_l) * 100) / (ui_100 * 256);
	if (ui_soc >= 100) {
		printf(CWFG_LOG "UI_SOC = %d larger than 100!\n", ui_soc);
		ui_soc = 100;
	}
	cw_bat->ic_soc_h = soc_h;
	cw_bat->ic_soc_l = soc_l;
	cw_bat->ui_soc = ui_soc;

	return 0;
}

/*
 * The TEMP register is an UNSIGNED 8bit read only register,
 * TEMP(C) = - 40 + Value(0x06 Reg) / 2
 */
static int cw_get_temp(struct cw_battery *cw_bat)
{
	int ret;
	unsigned char reg_val;

	ret = cw_read(cw_bat->dev, REG_TEMP, &reg_val);
	if (ret)
		return ret;

	cw_bat->temp = (int)reg_val * 10 / 2 - 400;

	return 0;
}

/* get complement code function */
static long get_complement_code(unsigned short raw_code)
{
	long complement_code;
	int dir;

	if (0 != (raw_code & COMPLEMENT_CODE_U16)) {
		dir = -1;
		raw_code = (0xFFFF - raw_code) + 1;
	} else {
		dir = 1;
	}
	complement_code = (long)raw_code * dir;

	return complement_code;
}

/*
 * CURRENT is a SIGNED 16bit register(0x0E 0x0F) that reports current
 * A/D converter result of the voltage across the current sense resistor.
 * The LSB of 0x0F is (52.4/32768)uV for CW2215 and CW2217,
 * the LSB of 0x0F is (125/32768)uV for CW2218.
 */
static int cw_get_current(struct cw_battery *cw_bat)
{
	int ret;
	unsigned char reg_val[2] = { 0, 0 };
	long long cw_current;
	unsigned short current_reg;

	ret = cw_read_word(cw_bat->dev, REG_CURRENT_H, reg_val);
	if (ret)
		return ret;

	current_reg = (reg_val[0] << 8) + reg_val[1];
	cw_current = get_complement_code(current_reg);
	if (((cw_bat->fw_version & CW2215_MARK) != 0) ||
	    ((cw_bat->fw_version & CW2217_MARK) != 0)) {
		cw_current = cw_current * 1600 / USER_RSENSE;
	} else if (((cw_bat->fw_version) != 0) &&
		   ((cw_bat->fw_version & 0xC0) == CW2218_MARK)) {
		cw_current = cw_current * 3815 / USER_RSENSE;
	} else {
		cw_current = 0;
		printf(CWFG_LOG "error! cw221x firmware read error!\n");
	}
	cw_bat->cw_current = cw_current;

	return 0;
}

/*
 * CYCLECNT is an UNSIGNED 16bit register(0xA4 0xA5) that counts
 * cycle life of the battery, the LSB of 0xA5 stands for 1/16 cycle.
 */
static int cw_get_cycle_count(struct cw_battery *cw_bat)
{
	int ret;
	unsigned char reg_val[2] = { 0, 0 };
	int cycle;

	ret = cw_read_word(cw_bat->dev, REG_CYCLE_H, reg_val);
	if (ret)
		return ret;

	cycle = (reg_val[0] << 8) + reg_val[1];
	cw_bat->cycle = cycle / 16;

	return 0;
}

/*
 * SOH (State of Health) is an UNSIGNED 8bit register(0xA6),
 * its range is 0x00 to 0x64, indicating 0 to 100%.
 */
static int cw_get_soh(struct cw_battery *cw_bat)
{
	int ret;
	unsigned char reg_val;
	int soh;

	ret = cw_read(cw_bat->dev, REG_SOH, &reg_val);
	if (ret)
		return ret;

	soh = reg_val + 5;
	if (soh >= 100)
		soh = 100;

	cw_bat->soh = soh;

	return 0;
}

/*
 * FW_VERSION register reports the firmware (FW) running in the chip.
 * Bit [7:6] = '01' stand for the CW2217, Bit [7:6] = '00' stand for
 * the CW2218 and Bit [7:6] = '10' stand for CW2215.
 */
static int cw_get_fw_version(struct cw_battery *cw_bat)
{
	int ret;
	unsigned char reg_val;

	ret = cw_read(cw_bat->dev, REG_FW_VERSION, &reg_val);
	if (ret)
		return ret;

	cw_bat->fw_version = reg_val;

	return 0;
}

static int cw_update_data(struct cw_battery *cw_bat)
{
	int ret = 0;

	ret += cw_get_voltage(cw_bat);
	ret += cw_get_current(cw_bat);
	ret += cw_get_capacity(cw_bat);
	ret += cw_get_temp(cw_bat);
	ret += cw_get_cycle_count(cw_bat);
	ret += cw_get_soh(cw_bat);

	return ret;
}

static int cw_init_data(struct cw_battery *cw_bat)
{
	int ret = 0;

	ret = cw_get_fw_version(cw_bat);
	if (ret != 0)
		return ret;

	ret = cw_get_chip_id(cw_bat);
	if (ret)
		return ret;
	ret = cw_update_data(cw_bat);
	if (ret)
		return ret;

	printf(CWFG_LOG "%s: chip_id=%d vol=%dmv cur=%ldma cap=%d temp=%d fw=0x%x cycle=%d soh=%d.\n",
	       "cw221x", cw_bat->chip_id, cw_bat->voltage, cw_bat->cw_current,
	       cw_bat->ui_soc, cw_bat->temp, cw_bat->fw_version,
	       cw_bat->cycle, cw_bat->soh);

	return ret;
}

/* CW221X update profile function, often called during initialization */
static int cw_config_start_ic(struct cw_battery *cw_bat)
{
	int ret;
	unsigned char reg_val;
	int count = 0;

	ret = cw221X_sleep(cw_bat);
	if (ret < 0)
		return ret;

	/* update new battery info */
	ret = cw_write_profile(cw_bat->dev, config_profile_info);
	if (ret < 0)
		return ret;

	/* set UPDATE_FLAG AND SOC INTERRUPT VALUE */
	reg_val = CW221X_UPDATE_FLG | GPIO_SOC_IRQ_VALUE;
	ret = cw_write(cw_bat->dev, REG_SOC_ALERT, &reg_val);
	if (ret < 0)
		return ret;

	/* close all interrupts */
	reg_val = 0;
	ret = cw_write(cw_bat->dev, REG_GPIO_CONFIG, &reg_val);
	if (ret < 0)
		return ret;

	ret = cw221X_active(cw_bat);
	if (ret < 0)
		return ret;

	while (1) {
		mdelay(CW_SLEEP_100MS);
		cw_read(cw_bat->dev, REG_IC_STATE, &reg_val);
		if (IC_READY_MARK == (reg_val & IC_READY_MARK))
			break;
		count++;
		if (count >= CW_SLEEP_COUNTS) {
			printf(CWFG_LOG "count:%d\n", count);
			cw221X_sleep(cw_bat);
			return -ETIMEDOUT;
		}
	}

	return 0;
}

/*
 * Get the cw221X running state,
 * determine whether the profile needs to be updated
 */
static int cw221X_get_state(struct cw_battery *cw_bat)
{
	int ret;
	unsigned char reg_val;
	int i;

	ret = cw_read(cw_bat->dev, REG_MODE_CONFIG, &reg_val);
	if (ret < 0)
		return ret;
	if (reg_val != CW221X_MODE_ACTIVE)
		return CW221X_NOT_ACTIVE;

	ret = cw_read(cw_bat->dev, REG_SOC_ALERT, &reg_val);
	if (ret < 0)
		return ret;
	if (0x00 == (reg_val & CW221X_UPDATE_FLG))
		return CW221X_PROFILE_NOT_READY;

	for (i = 0; i < SIZE_OF_PROFILE; i++) {
		ret = cw_read(cw_bat->dev, (REG_BAT_PROFILE + i), &reg_val);
		if (ret < 0)
			return ret;
		if (config_profile_info[i] != reg_val)
			break;
	}
	if (i != SIZE_OF_PROFILE)
		return CW221X_PROFILE_NEED_UPDATE;

	return 0;
}

/* CW221X init function, often called during initialization */
static int cw_init(struct cw_battery *cw_bat)
{
	int ret;

	ret = cw_get_chip_id(cw_bat);
	if (ret < 0) {
		printf(CWFG_LOG "iic read write error1\n");
		return ret;
	}
	if (cw_bat->chip_id != IC_VCHIP_ID) {
		printf(CWFG_LOG "not cw221X, chip_id:0x%x\n", cw_bat->chip_id);
		return -ENODEV;
	}

	ret = cw221X_get_state(cw_bat);
	if (ret < 0) {
		printf(CWFG_LOG "iic read write error2\n");
		return ret;
	}

	if (ret != 0) {
		ret = cw_config_start_ic(cw_bat);
		if (ret < 0)
			return ret;
	}

	return 0;
}

int gauge_power_init(void)
{
	int ret;
	int loop = 0;
	struct cw_battery *cw_bat = &cw_bat_data;

	printf(CWFG_LOG "battery gauge ic cw221x init\n");

	cw_load_profile();

	ret = i2c_get_chip_for_busnum(I2C_GAUGE_BUS_NUM, I2C_GAUGE_ADDR,
				      I2C_GAUGE_ADDR_LEN, &cw_bat->dev);
	if (ret) {
		printf(CWFG_LOG "Cannot find GAUGE IC!\n");
		return ret;
	}

	ret = cw_init(cw_bat);
	while ((loop++ < CW_RETRY_COUNT) && (ret != 0)) {
		mdelay(CW_SLEEP_200MS);
		ret = cw_init(cw_bat);
	}
	if (ret) {
		printf(CWFG_LOG "%s: cw221X init fail!\n", __func__);
		return ret;
	}

	ret = cw_init_data(cw_bat);
	if (ret) {
		printf(CWFG_LOG "%s: cw221X init data fail!\n", __func__);
		return ret;
	}

	return 0;
}

/*
 * Refresh and get full battery info from gauge ic:
 * soc(0-100), voltage(uV), current(uA), temp(0.1C), cycle, soh(0-100).
 */
int gauge_get_info(struct gauge_info *info)
{
	int ret;

	if (!cw_bat_data.dev)
		return -ENODEV;

	ret = cw_update_data(&cw_bat_data);
	if (ret)
		return -EIO;

	info->soc = cw_bat_data.ui_soc;
	info->voltage_uv = cw_bat_data.voltage * CW_VOL_UNIT;
	info->current_ua = cw_bat_data.cw_current * CW_CUR_UNIT;
	info->temp_degc_x10 = cw_bat_data.temp;
	info->cycle = cw_bat_data.cycle;
	info->soh = cw_bat_data.soh;

	return 0;
}

int gauge_get_capacity(int *soc)
{
	*soc = cw_bat_data.ui_soc;

	return 0;
}

int gauge_get_voltage(int *uv)
{
	*uv = cw_bat_data.voltage * CW_VOL_UNIT;

	return 0;
}

/*
 * Refresh and get battery temperature only from gauge ic, 0.1C unit.
 * Lighter than gauge_get_info(), used by charger driver for
 * battery-presence detection: cw221x reports -40.0C (raw reg 0x06 = 0)
 * when no battery is attached.
 */
int gauge_get_temperature(int *temp_degc_x10)
{
	int ret;
	unsigned char reg_val;

	if (!cw_bat_data.dev)
		return -ENODEV;

	ret = cw_read(cw_bat_data.dev, REG_TEMP, &reg_val);
	if (ret)
		return ret;

	cw_bat_data.temp = (int)reg_val * 10 / 2 - 400;
	*temp_degc_x10 = cw_bat_data.temp;

	return 0;
}
