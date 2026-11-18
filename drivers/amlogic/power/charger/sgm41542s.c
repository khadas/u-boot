// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (C) 2026 Amlogic, Inc & SGMICRO Incorporated.
 *
 * SGM41542SAM charger ic bringup driver for u-boot,
 * port from kernel common_drivers/drivers/power/charger/sgm41542s.c
 */

#include <stdio.h>
#include <errno.h>
#include <dm.h>
#include <dm/ofnode.h>
#include <i2c.h>
#include <linux/bitops.h>
#include <asm/gpio.h>
#include <amlogic/aml_charger.h>
#include <amlogic/aml_gauge.h>
#include "sgm41542s.h"

/* by402 charger ic sgm41542s without ntc*/
#define CHARGER_HAS_NTC 0

#define I2C_CHARGER_BUS_NUM		0
#define I2C_CHARGER_ADDR		0x6b
#define I2C_CHARGER_ADDR_LEN		1

/* charger detect pin BAT_CHR_STAT, wired to sgm41542s STAT pin */
#define SGM_BAT_CHR_STAT_GPIO		"GPIOD_16"

#define SGM_LOG "[CHARGER] "

static const char *const sgm41542s_vbus_types[] = {
	"NOT_INPUT",
	"SDP",
	"CDP",
	"DCP",
	"reserved",
	"UNKNOWN",
	"NON_STANDARD",
	"OTG"
};

static const char *const sgm41542s_chrg_status[] = {
	"Charge_Disable",
	"Pre_Charge",
	"Fast_Charging",
	"Charging_Terminated",
};

static const char *const sgm41542s_psy_status[] = {
	"Unknown",
	"Charging",
	"Discharging",
	"Not_Battery",
	"Full",
};

static struct udevice *sgm_dev;
static struct charger_status sgm_status;

static int sgm_read_reg(struct udevice *dev, u8 reg, u8 *val)
{
	int ret;

	ret = dm_i2c_read(dev, reg, val, 1);
	if (ret)
		printf(SGM_LOG "i2c read reg 0x%02x fail %d\n", reg, ret);

	return ret;
}

static int sgm_write_reg(struct udevice *dev, u8 reg, u8 val)
{
	int ret;

	ret = dm_i2c_write(dev, reg, &val, 1);
	if (ret)
		printf(SGM_LOG "i2c write reg 0x%02x fail %d\n", reg, ret);

	return ret;
}

/*
 * Read and update charger status:
 * vbus_type, charge status, power good and fault from STAT regs,
 * vbat/vbus from ADC, need adc conversion enabled at init first.
 * plug status is same as kernel POWER_SUPPLY_PROP_ONLINE: pg_stat only.
 * Battery presence is detected by the cw221x gauge temperature:
 * gauge reports -40.0C when no battery is attached, then psy_stat
 * is POWER_SUPPLY_STATUS_NOT_BATTERY. Requires gauge_power_init()
 * to run before charger_power_init() at board init.
 */
static int sgm_update_status(struct udevice *dev, struct charger_status *st)
{
	u8 stat1, fault, vbus, vbat, vsys, ibus, ibat, ctrl1;
	u32 vbus_type, chg_stat, chg_en;
	int temp_x10;
	int bat_present = 1;
	int ret;

	if (!dev)
		return -ENODEV;

	if (sgm_read_reg(dev, SGM41542S_CHRG_STAT_1, &stat1))
		return -EIO;
	if (sgm_read_reg(dev, SGM41542S_CHRG_FAULT, &fault))
		return -EIO;
	if (sgm_read_reg(dev, SGM41542S_CHRG_VBAT_ADC, &vbat))
		return -EIO;
	if (sgm_read_reg(dev, SGM41542S_CHRG_VSYS_ADC, &vsys))
		return -EIO;
	if (sgm_read_reg(dev, SGM41542S_CHRG_VBUS_ADC, &vbus))
		return -EIO;
	if (sgm_read_reg(dev, SGM41542S_CHRG_IBAT_ADC, &ibat))
		return -EIO;
	if (sgm_read_reg(dev, SGM41542S_CHRG_IBUS_ADC, &ibus))
		return -EIO;
	if (sgm_read_reg(dev, SGM41542S_CHRG_CTRL_1, &ctrl1))
		return -EIO;

	vbus_type = stat1 & SGM41542S_VBUS_STAT_MASK;
	chg_stat = stat1 & SGM41542S_CHG_STAT_MASK;
	chg_en = ctrl1 & SGM41542S_CHRG_EN;

	/* gauge temp -40.0C means no battery attached, gauge must be
	 * initialized first; on gauge error also keep battery-no state
	 */
	ret = gauge_get_temperature(&temp_x10);
	if (ret || temp_x10 <= -400)
		bat_present = 0;

	sgm_status.plugged = !!(stat1 & SGM41542S_PG_STAT);
	sgm_status.vbus_type = vbus_type >> SGM41542S_VBUS_STAT_SHIFT;
	sgm_status.chg_stat = chg_stat >> SGM41542S_CHG_STAT_SHIFT;
	sgm_status.chg_en = chg_en >> SGM41542S_CHRG_EN_SHIFT;
	charger_get_stat_gpio(&sgm_status.gpio);
	charger_get_ship_mode(&sgm_status.ship);

	/* map to kernel POWER_SUPPLY_PROP_STATUS */
	if (vbus_type == SGM41542S_NOT_INPUT || vbus_type == SGM41542S_OTG_MODE) {
		sgm_status.psy_stat = POWER_SUPPLY_STATUS_DISCHARGING;
#if CHARGER_HAS_NTC
	} else if (chg_stat == SGM41542S_NOT_CHARGING) {
#else
	} else if (!bat_present) {
#endif
		sgm_status.psy_stat = POWER_SUPPLY_STATUS_NOT_BATTERY;
	} else if (chg_stat == SGM41542S_PRECHRG || chg_stat == SGM41542S_FAST_CHRG) {
		sgm_status.psy_stat = POWER_SUPPLY_STATUS_CHARGING;
	} else if (chg_stat == SGM41542S_TERM_CHRG) {
		sgm_status.psy_stat = POWER_SUPPLY_STATUS_FULL;
	} else { /* other is unknown*/
		sgm_status.psy_stat = POWER_SUPPLY_STATUS_UNKNOWN;
	}

	sgm_status.pg_stat = !!(stat1 & SGM41542S_PG_STAT);
	sgm_status.fault = fault;
	sgm_status.vbat_uv = vbat * 10980 + 2304000;
	sgm_status.vsys_uv = vsys * 10980 + 2304000;
	sgm_status.vbus_uv = vbus ? vbus * 50000 + 2600000 : 0;
	sgm_status.ibat_ua = ibat * 25100;
	sgm_status.ibus_ua = ibus * 25100;
	if (st)
		*st = sgm_status;

	return 0;
}

static void sgm_dump_status(struct udevice *dev)
{
	if (sgm_update_status(dev, NULL))
		return;

	printf(SGM_LOG "usb plug:%s, vbus_type:%s, chg_stat:%s, psy_stat:%s, pg:%d, fault:0x%02x, vbus:%duV, vbat:%duV\n",
	       sgm_status.plugged ? "plugged" : "unplugged",
	       sgm41542s_vbus_types[sgm_status.vbus_type],
	       sgm41542s_chrg_status[sgm_status.chg_stat],
	       sgm41542s_psy_status[sgm_status.psy_stat],
	       sgm_status.pg_stat, sgm_status.fault,
	       sgm_status.vbus_uv, sgm_status.vbat_uv);
}

static ofnode sgm_get_charger_node(void)
{
	struct udevice *bus;
	ofnode node;
	u32 reg;

	if (uclass_get_device_by_seq(UCLASS_I2C, I2C_CHARGER_BUS_NUM, &bus))
		return ofnode_null();

	ofnode_for_each_subnode(node, dev_ofnode(bus)) {
		if (!ofnode_device_is_compatible(node, "sgmicro,sgm41542s")) {
			printf(SGM_LOG "dts node no compatible.\n");
			continue;
		}
		if (!ofnode_read_u32(node, "reg", &reg) &&
		    reg == I2C_CHARGER_ADDR)
			return node;
	}

	return ofnode_null();
}

int charger_power_init(void)
{
	struct udevice *dev;
	ofnode node;
	u32 vreg_uv;
	int ret;
	uint8_t data;

	printf(SGM_LOG "charger ic sgm41542s set ibus to max:\n");

	ret = i2c_get_chip_for_busnum(I2C_CHARGER_BUS_NUM, I2C_CHARGER_ADDR,
				      I2C_CHARGER_ADDR_LEN, &dev);
	if (ret) {
		printf(SGM_LOG "Cannot find CHARGER IC!\n");
		return ret;
	}

	ret = dm_i2c_read(dev, SGM41542S_PART_INFO, &data, sizeof(data));
	if (ret) {
		printf(SGM_LOG "dm_i2c_read part info fail!\n");
		return ret;
	}
	printf(SGM_LOG "part info 0x0b:0x%02x, pn %s\n", data,
	       (data & SGM41542S_PN_MASK) == SGM41542S_PN_SGM41542S ? "sgm41542s" :
	       (data & SGM41542S_PN_MASK) == SGM41542S_PN_SGM41516S ? "sgm41516s" :
	       "unknown");

	ret = dm_i2c_read(dev, SGM41542S_INPUT_CURR_LIMIT, &data, sizeof(data));
	if (ret) {
		printf(SGM_LOG "dm_i2c_read fail!\n");
		return ret;
	}
	printf(SGM_LOG "charger get default 0x0:0x%x.\n", data);

	data &= ~SGM41542S_IINDPM_I_MASK;
	data |= SGM41542S_IINDPM_I_MAX_uA_BIT & SGM41542S_IINDPM_I_MASK;

	ret = sgm_write_reg(dev, SGM41542S_INPUT_CURR_LIMIT, data);
	if (ret)
		return ret;

	ret = dm_i2c_read(dev, SGM41542S_INPUT_CURR_LIMIT, &data, sizeof(data));
	if (ret) {
		printf(SGM_LOG "dm_i2c_read fail!\n");
		return ret;
	}
	printf(SGM_LOG "charger get after 0x0:0x%x.\n", data);

	/* set charge voltage from dts, keep ic default if not defined */
	node = sgm_get_charger_node();
	if (ofnode_valid(node) &&
	    !ofnode_read_u32(node, "vreg-microvolt", &vreg_uv)) {
		if (vreg_uv < SGM41542S_VREG_V_MIN_uV ||
		    vreg_uv > SGM41542S_VREG_V_MAX_uV) {
			printf(SGM_LOG "vreg:%duV out of range [%duV,%duV], skip\n",
			       vreg_uv, SGM41542S_VREG_V_MIN_uV,
			       SGM41542S_VREG_V_MAX_uV);
		} else {
			ret = sgm_read_reg(dev, SGM41542S_BAT_VOLT_LIMIT,
					   &data);
			if (!ret) {
				data &= ~SGM41542S_VREG_V_MASK;
				data |= (((vreg_uv -
					   SGM41542S_VREG_V_MIN_uV) /
					  SGM41542S_VREG_V_STEP_uV) <<
					 SGM41542S_VREG_V_SHIFT) &
					SGM41542S_VREG_V_MASK;
				if (sgm_write_reg(dev,
						  SGM41542S_BAT_VOLT_LIMIT,
						  data))
					printf(SGM_LOG "set vreg:%duV fail\n",
					       vreg_uv);
				else
					printf(SGM_LOG "set vreg:%duV\n",
					       vreg_uv);
			}
		}
	}

	/* set default charge current 2.04A, same as kernel ichrg def */
	ret = sgm_read_reg(dev, SGM41542S_CHRG_CURR_LIMIT, &data);
	if (!ret) {
		data &= ~SGM41542S_ICHRG_CUR_MASK;
		data |= (SGM41542S_ICHRG_I_DEF_uA / SGM41542S_ICHRG_I_STEP_uA) &
			SGM41542S_ICHRG_CUR_MASK;
		sgm_write_reg(dev, SGM41542S_CHRG_CURR_LIMIT, data);
	}

	/* disable safety timer watchdog, same as kernel set_watchdog_timer(0) */
	ret = sgm_read_reg(dev, SGM41542S_CHRG_CTRL_2, &data);
	if (!ret) {
		data &= ~SGM41542S_WDT_TIMER_MASK;
		sgm_write_reg(dev, SGM41542S_CHRG_CTRL_2, data);
	}

	/* enable adc conversion, same as kernel sgm41542s_adc_enable(true) */
	ret = sgm_read_reg(dev, SGM41542S_CHRG_CTRL_9, &data);
	if (!ret) {
		data |= SGM41542S_CONV_START | SGM41542S_CONV_RATE;
		sgm_write_reg(dev, SGM41542S_CHRG_CTRL_9, data);
	}

	sgm_dump_status(dev);
	sgm_dev = dev;

	/* enable charger, same as kernel sgm41542s_enable_charger */
	ret = charger_set_charge_en(1);
	if (ret)
		printf(SGM_LOG "set charge en fail, ret:%d\n", ret);

	/* set default no ship at boot*/
	ret = charger_set_ship_mode(0);
	if (ret)
		printf(SGM_LOG "set default no ship fail, ret:%d\n", ret);

	/*
	 * check psy status: no battery reported, enter dis charge to cut vsys leak.
	 * only check one time at boot;
	 */
	if (sgm_status.psy_stat == POWER_SUPPLY_STATUS_NOT_BATTERY) {
		printf(SGM_LOG "psy status no battery, disable charge.\n");
		charger_set_charge_en(0);
		//charger_set_ship_mode(1);
	}

	printf(SGM_LOG "init done ... ...\n");
	return 0;
}

/*
 * Get usb plug status, read from charger ic status regs on demand,
 * so plug in/out event is refreshed by every call.
 * plugged: 1 usb plugged in, 0 unplugged.
 */
int charger_get_plug_status(int *plugged)
{
	int ret;

	ret = sgm_update_status(sgm_dev, NULL);
	if (ret)
		return ret;

	*plugged = sgm_status.plugged;

	return 0;
}

/*
 * Get full charger status:
 * plugged, vbus_type, chg_stat, pg_stat, fault and vbat_uv.
 */
int charger_get_status(struct charger_status *status)
{
	return sgm_update_status(sgm_dev, status);
}

/*
 * Set charging en & dis:
 * enable: 1 set charging en;
 *         0 set charging dis;
 */
int charger_set_charge_en(int enable)
{
	u8 data;
	int ret;

	if (!sgm_dev)
		return -ENODEV;

	ret = sgm_read_reg(sgm_dev, SGM41542S_CHRG_CTRL_1, &data);
	if (ret)
		return ret;

	if (enable)
		data |= SGM41542S_CHRG_EN;
	else
		data &= ~SGM41542S_CHRG_EN;

	ret = sgm_write_reg(sgm_dev, SGM41542S_CHRG_CTRL_1, data);
	if (ret)
		return ret;

	printf(SGM_LOG "charge en: %s\n", enable ? "enabled" : "disable");

	return 0;
}

/*
 * Set charger ic ship mode:
 * enable: 1 set BATFET_DIS, batfet off, system power off in ship mode;
 *         0 clear BATFET_DIS flag.
 */
int charger_set_ship_mode(int enable)
{
	u8 data;
	int ret;

	if (!sgm_dev)
		return -ENODEV;

	ret = sgm_read_reg(sgm_dev, SGM41542S_CHRG_CTRL_4, &data);
	if (ret)
		return ret;

	if (enable)
		data |= SGM41542S_BATFET_DIS;
	else
		data &= ~SGM41542S_BATFET_DIS;

	ret = sgm_write_reg(sgm_dev, SGM41542S_CHRG_CTRL_4, data);
	if (ret)
		return ret;

	printf(SGM_LOG "ship mode %s\n", enable ? "enabled" : "cleared");

	return 0;
}

/* Get charger ic ship mode flag */
int charger_get_ship_mode(int *enabled)
{
	u8 data;
	int ret;

	if (!sgm_dev)
		return -ENODEV;

	ret = sgm_read_reg(sgm_dev, SGM41542S_CHRG_CTRL_4, &data);
	if (ret)
		return ret;

	*enabled = !!(data & SGM41542S_BATFET_DIS);

	return 0;
}

/*
 * Read BAT_CHR_STAT gpio (GPIOD_16, wired to sgm41542s STAT pin).
 * STAT pin is open-drain with external pull-up:
 *   level 0: charging (pre/fast charge), or charger fault blinking
 *   level 1: not charging (no charger / charge terminated / fault)
 * Use as charger-presence hint together with charger_get_status().
 */
int charger_get_stat_gpio(int *stat)
{
	unsigned int gpio;
	int val;
	int ret;

 #ifdef CONFIG_DM_GPIO
	ret = gpio_lookup_name(SGM_BAT_CHR_STAT_GPIO, NULL, NULL, &gpio);
	if (ret) {
		printf(SGM_LOG "gpio '%s' not found\n", SGM_BAT_CHR_STAT_GPIO);
		return -ENODEV;
	}

	ret = gpio_request(gpio, "bat_chr_stat");
	if (ret && ret != -EBUSY) {
		printf(SGM_LOG "gpio request '%s' fail %d\n", SGM_BAT_CHR_STAT_GPIO, ret);
		return ret;
	}

	gpio_direction_input(gpio);
	val = gpio_get_value(gpio);
	gpio_free(gpio);

	if (val < 0) {
		printf(SGM_LOG "gpio get '%s' value fail %d\n", SGM_BAT_CHR_STAT_GPIO, val);
		return -EIO;
	}

	*stat = val;

	return 0;
#else
	printf(SGM_LOG "dm gpio not enabled\n");
	return -EOPNOTSUPP;
#endif
}

