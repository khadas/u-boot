/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2026 Amlogic, Inc & SGMICRO Incorporated.
 *
 * Amlogic u-boot charger ic interface for sgm41542s
 */

#ifndef _AML_CHARGER_H_
#define _AML_CHARGER_H_

/* charge status, same as kernel POWER_SUPPLY_PROP_STATUS */
#define POWER_SUPPLY_STATUS_UNKNOWN		0
#define POWER_SUPPLY_STATUS_CHARGING		1
#define POWER_SUPPLY_STATUS_DISCHARGING		2
#define POWER_SUPPLY_STATUS_NOT_BATTERY		3
#define POWER_SUPPLY_STATUS_FULL		4

//VBUS type
#define POWER_SUPPLY_SGM41542S_NOT_INPUT	0
#define POWER_SUPPLY_SGM41542S_USB_SDP		1
#define POWER_SUPPLY_SGM41542S_USB_CDP		2
#define POWER_SUPPLY_SGM41542S_USB_DCP		3
#define POWER_SUPPLY_SGM41542S_RESERVED		4
#define POWER_SUPPLY_SGM41542S_UNKNOWN		5
#define POWER_SUPPLY_SGM41542S_NON_STANDARD	6
#define POWER_SUPPLY_SGM41542S_OTG_MODE		7

struct charger_status {
	int plugged;		/* 1 usb plugged in, 0 unplugged */
	int gpio;		/* gpio level (0 charging, 1 not) */
	int ship;		/* ship level (0 default, 1 ship) */
	int chg_en;		/* charger en (0 dis, 1 en) */
	int vbus_type;		/* NOT_INPUT/SDP/CDP/DCP/UNKNOWN/NON_STANDARD/OTG */
	int chg_stat;		/* Charge_Disable/Pre_Charge/Fast_Charging/Terminated */
	int psy_stat;		/* POWER_SUPPLY_STATUS_* value, power supply status */
	int pg_stat;		/* power good */
	int fault;		/* reg 0x09 raw fault value */
	u32 vbus_uv;		/* vbus voltage in uV, 0 means no vbus */
	u32 ibus_ua;		/* ibus current in uA, 0 means no ibus */
	u32 vbat_uv;		/* battery voltage in uV */
	u32 vsys_uv;		/* system voltage in uV */
	u32 ibat_ua;		/* battery current in uA */
};

/* init charger ic at board_init, set ibus to max */
int charger_power_init(void);

/* get usb plug status, refreshed from charger ic status regs on demand */
int charger_get_plug_status(int *plugged);

/* get full charger status: plug/vbus type/charge status/power good/fault/vbat */
int charger_get_status(struct charger_status *status);

/*
 * fallback to BAT_CHR_STAT gpio when charger ic i2c is not reachable.
 * read BAT_CHR_STAT gpio (GPIOD_16) level,
 * sgm41542s STAT pin is open-drain, pulled low while charging,
 * returns 0 ok with *stat = gpio level (0 charging, 1 not), -1 err
 */
int charger_get_stat_gpio(int *stat);

/* set charger ic ship mode, 1 enter ship mode(power off batfet),
 * 0 clear ship mode flag
 */
int charger_set_ship_mode(int enable);

/* get charger ic ship mode flag */
int charger_get_ship_mode(int *enabled);

/* set charger ic charging en: 1 charging enable,
 * 0 charging disable
 */
int charger_set_charge_en(int enable);

#endif /* __AML_CHARGER_H__ */
