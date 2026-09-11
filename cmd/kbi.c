// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Khadas Technology Co.,Ltd. All rights reserved.
 */

#include <command.h>
#include <adc.h>
#include <dm.h>
#include <dm/uclass.h>
#include <env.h>
#include <errno.h>
#include <i2c.h>
#include <linux/delay.h>
#include <linux/libfdt.h>
#include <linux/string.h>
#include <linux/types.h>
#include <asm/global_data.h>
#include <asm/amlogic/arch/bl31_apis.h>

DECLARE_GLOBAL_DATA_PTR;

#define SCPI_CMD_SDCARD_BOOT	0xB2
#define KBI_MCU_ADDR		0x18
#define KBI_MCU_I2C_BUS		0

#define REG_MAC			0x06
#define REG_USID		0x0c
#define REG_VERSION		0x13
#define REG_BOOT_MODE		0x20
#define REG_BOOT_EN_WOL		0x21
#define REG_BOOT_EN_RTC		0x22
#define REG_BOOT_EN_GPIO	0x23
#define REG_BOOT_EN_DCIN	0x25
#define REG_BOOT_EN_KEY		0x26
#define REG_LED_SYSTEM_ON_MODE	0x28
#define REG_LED_SYSTEM_OFF_MODE	0x29
#define REG_MAC_SWITCH		0x2d
#define REG_POWER_OFF		0x80
#define REG_POWER_STATE		0x86
#define REG_WOL_RESETFLAG	0x87
#define REG_DEV_ID1			0xe0
#define REG_DEV_ID2			0xe1
#define REG_DEV_ID3			0xe2

#define BOOT_EN_WOL		0
#define BOOT_EN_RTC		1
#define BOOT_EN_DCIN		3
#define BOOT_EN_KEY		4
#define BOOT_EN_GPIO		5

#define LED_OFF_MODE		0
#define LED_ON_MODE		1
#define LED_BREATHE_MODE	2
#define LED_HEARTBEAT_MODE	3

#define LED_SYSTEM_OFF		0
#define LED_SYSTEM_ON		1

#define BOOT_MODE_SPI		0
#define BOOT_MODE_EMMC		1

#define FORCERESET_WOL		0
#define FORCERESET_GPIO		1

#define VERSION_LENGTH		2
#define MAC_LENGTH		6

#define HW_VERSION_ADC_VALUE_TOLERANCE	0x28
#define HW_VERSION_ADC_VAL_VIM_5_V10    0x0
#define HW_VERSION_UNKNOWN		0x00

#define HW_VERSION_VIM_5_V10    0x50

static const char * const led_mode_str[] = {
	"off", "on", "breathe", "heartbeat"
};

static struct udevice *kbi_mcu_dev;

static int kbi_find_dev_from_fdt(struct udevice **devp)
{
	struct udevice *bus;
	const fdt32_t *val;
	int node, i2c_node, ret;
	uint i2c_addr;

	if (!gd->fdt_blob)
		return -ENOENT;

	node = fdt_node_offset_by_compatible(gd->fdt_blob, -1, "khadas,mcu");
	if (node < 0)
		return node;

	val = fdt_getprop(gd->fdt_blob, node, "reg", NULL);
	if (!val)
		return -EINVAL;
	i2c_addr = fdt32_to_cpu(*val);

	i2c_node = fdt_parent_offset(gd->fdt_blob, node);
	if (i2c_node < 0)
		return i2c_node;

	ret = uclass_get_device_by_of_offset(UCLASS_I2C, i2c_node, &bus);
	if (ret)
		return ret;

	return i2c_get_chip(bus, i2c_addr, 1, devp);
}

static int kbi_find_dev_by_bus(int busnum, struct udevice **devp)
{
	struct udevice *bus;
	int ret;

	ret = uclass_get_device_by_seq(UCLASS_I2C, busnum, &bus);
	if (ret)
		return ret;

	return i2c_get_chip(bus, KBI_MCU_ADDR, 1, devp);
}

static int kbi_find_dev_by_scan(struct udevice **devp)
{
	struct udevice *bus;
	int ret;

	for (ret = uclass_first_device_check(UCLASS_I2C, &bus);
	     bus;
	     ret = uclass_next_device_check(&bus)) {
		if (ret)
			continue;
		if (!i2c_get_chip(bus, KBI_MCU_ADDR, 1, devp))
			return 0;
	}

	return -ENODEV;
}

static int kbi_get_dev(struct udevice **devp)
{
	int ret;

	if (kbi_mcu_dev) {
		*devp = kbi_mcu_dev;
		return 0;
	}

	ret = kbi_find_dev_from_fdt(&kbi_mcu_dev);
	if (ret)
		ret = kbi_find_dev_by_bus(KBI_MCU_I2C_BUS, &kbi_mcu_dev);
	if (ret)
		ret = kbi_find_dev_by_scan(&kbi_mcu_dev);
	if (ret)
		return ret;

	*devp = kbi_mcu_dev;
	return 0;
}

static int kbi_reg_read(u8 reg, u8 *value)
{
	struct udevice *dev;
	int ret;

	ret = kbi_get_dev(&dev);
	if (ret)
		return ret;

	return dm_i2c_read(dev, reg, value, 1);
}

static int kbi_reg_write(u8 reg, u8 value)
{
	struct udevice *dev;
	int ret;

	ret = kbi_get_dev(&dev);
	if (ret)
		return ret;

	return dm_i2c_write(dev, reg, &value, 1);
}

static int kbi_i2c_read(u8 reg)
{
	u8 value;
	int ret;

	ret = kbi_reg_read(reg, &value);
	if (ret) {
		printf("Error reading MCU reg 0x%02x: %d\n", reg, ret);
		return ret;
	}

	return value;
}

static int kbi_i2c_write_checked(u8 reg, u8 value)
{
	int ret;

	ret = kbi_reg_write(reg, value);
	if (ret)
		printf("Error writing MCU reg 0x%02x: %d\n", reg, ret);

	return ret;
}

static int kbi_i2c_read_block(u8 start_reg, int count, int val[])
{
	int i, ret;
	u8 value;

	for (i = 0; i < count; i++) {
		ret = kbi_reg_read(start_reg + i, &value);
		if (ret) {
			printf("Error reading MCU reg 0x%02x: %d\n",
			       start_reg + i, ret);
			return ret;
		}
		val[i] = value;
	}

	return 0;
}

static unsigned char chartonum(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'A' && c <= 'F')
		return (c - 'A') + 10;
	if (c >= 'a' && c <= 'f')
		return (c - 'a') + 10;

	return 0;
}

static int get_forcereset_wol(bool is_print)
{
	int enable = kbi_i2c_read(REG_BOOT_EN_WOL);

	if (enable < 0)
		return enable;
	if (is_print)
		printf("wol forcereset: %s\n",
		       enable & 0x02 ? "enable" : "disable");
	env_set("wol_forcereset", enable & 0x02 ? "1" : "0");

	return enable;
}

static int get_wol(bool is_print)
{
	int enable = kbi_i2c_read(REG_BOOT_EN_WOL);

	if (enable < 0)
		return enable;
	if (is_print)
		printf("boot wol: %s\n", enable & 0x01 ? "enable" : "disable");
	env_set("wol_enable", enable & 0x01 ? "1" : "0");

	return enable;
}

static int set_wol(bool is_shutdown, int enable)
{
	char cmd[64];
	int mac_addr[MAC_LENGTH] = {0};
	int mode, ret, i;
	char *s;

	if (enable & 0x01) {
		if (is_shutdown) {
			run_command("phyreg w 31 0", 0);
			run_command("phyreg w 0 0", 0);
		} else {
			run_command("phyreg w 31 0", 0);
			run_command("phyreg w 0 0x1040", 0);
		}

		mode = kbi_i2c_read(REG_MAC_SWITCH);
		if (mode < 0)
			return mode;

		if (mode == 1) {
			ret = kbi_i2c_read_block(REG_MAC, MAC_LENGTH, mac_addr);
			if (ret)
				return ret;
		} else {
			run_command("efuse mac", 0);
			s = env_get("eth_mac");
			if (s && strcmp(s, "00:00:00:00:00:00")) {
				printf("getmac = %s\n", s);
				for (i = 0; i < MAC_LENGTH && s[0] && s[1]; i++) {
					mac_addr[i] = chartonum(s[0]) << 4 |
						      chartonum(s[1]);
					s += 3;
				}
			}
		}

		run_command("phyreg w 31 0xd8c", 0);
		snprintf(cmd, sizeof(cmd), "phyreg w 16 0x%02x%02x",
			 mac_addr[1], mac_addr[0]);
		run_command(cmd, 0);
		snprintf(cmd, sizeof(cmd), "phyreg w 17 0x%02x%02x",
			 mac_addr[3], mac_addr[2]);
		run_command(cmd, 0);
		snprintf(cmd, sizeof(cmd), "phyreg w 18 0x%02x%02x",
			 mac_addr[5], mac_addr[4]);
		run_command(cmd, 0);
		run_command("phyreg w 31 0", 0);

		run_command("phyreg w 31 0xd8a", 0);
		run_command("phyreg w 16 0x1000", 0);
		run_command("phyreg w 17 0x9fff", 0);
		run_command("phyreg w 31 0", 0);

		run_command("phyreg w 31 0xd8a", 0);
		run_command("phyreg w 19 0x8002", 0);
		run_command("phyreg w 31 0", 0);

		run_command("phyreg w 31 0xd40", 0);
		run_command("phyreg w 22 0x20", 0);
		run_command("phyreg w 31 0", 0);
	} else {
		run_command("phyreg w 31 0xd8a", 0);
		run_command("phyreg w 16 0", 0);
		run_command("phyreg w 17 0x7fff", 0);
		run_command("phyreg w 19 0", 0);
		run_command("phyreg w 31 0", 0);

		run_command("phyreg w 31 0xd40", 0);
		run_command("phyreg w 22 0", 0);
		run_command("phyreg w 31 0", 0);
	}

	return kbi_i2c_write_checked(REG_BOOT_EN_WOL, enable);
}

static int get_version(void)
{
	int version[VERSION_LENGTH];
	int i, ret;

	ret = kbi_i2c_read_block(REG_VERSION, VERSION_LENGTH, version);
	if (ret)
		return ret;

	printf("version: ");
	for (i = 0; i < VERSION_LENGTH; i++)
		printf("%x", version[i]);
	printf("\n");

	return 0;
}

static void get_mac(void)
{
	run_command("efuse mac", 0);
	if (env_get("eth_mac"))
		printf("mac=%s\n", env_get("eth_mac"));
}

static const char *hw_version_str(int hw_ver)
{
	switch (hw_ver) {
	case HW_VERSION_VIM_5_V10:
	    return "VIM-5.V10";
	default:
		return "Unknow";
	}
}

static int get_hw_version(void)
{
	struct udevice *dev;
	int val = 0;
	unsigned int current_mode = ADC_MODE_AVERAGE;
	int current_channel = 1;
	int hw_ver, ret;

	ret = uclass_get_device_by_name(UCLASS_ADC, "adc", &dev);
	if (ret)
		ret = uclass_first_device_err(UCLASS_ADC, &dev);
	if (ret)
		return ret;

	ret = adc_set_mode(dev, current_channel, current_mode);
	if (ret) {
		pr_err("current platform does not support mode\n");
		return ret;
	}

	udelay(100);
	ret = adc_channel_single_shot_mode("adc", current_mode,
					   current_channel, &val);
	if (ret)
		return ret;

	printf("SARADC channel(%d) is %d.\n", current_channel, val);

	if (val >= HW_VERSION_ADC_VAL_VIM_5_V10 -
			HW_VERSION_ADC_VALUE_TOLERANCE &&
		val <= HW_VERSION_ADC_VAL_VIM_5_V10 +
			HW_VERSION_ADC_VALUE_TOLERANCE)
		hw_ver = HW_VERSION_VIM_5_V10;
	else
		hw_ver = HW_VERSION_UNKNOWN;

	printf("saradc: 0x%x, hw_ver: 0x%x (%s)\n",
	       val, hw_ver, hw_version_str(hw_ver));
	env_set("hwver", hw_version_str(hw_ver));

	return 0;
}

static void get_usid(int is_print)
{
	run_command("efuse usid", 0);
	if (is_print && env_get("usid"))
		printf("usid=%s\n", env_get("usid"));
}

static int get_power_state(void)
{
	int val = kbi_i2c_read(REG_POWER_STATE);

	if (val < 0)
		return val;

	if (val == 0) {
		printf("normal power on\n");
		env_set("power_state", "0");
	} else if (val == 1) {
		printf("abort power off\n");
		env_set("power_state", "1");
	} else if (val == 2) {
		printf("normal power off\n");
		env_set("power_state", "2");
	} else {
		printf("state err\n");
		env_set("power_state", "f");
	}

	return 0;
}

static int set_bootmode(int mode)
{
	return kbi_i2c_write_checked(REG_BOOT_MODE, mode);
}

static int get_bootmode(void)
{
	int mode = kbi_i2c_read(REG_BOOT_MODE);

	if (mode < 0)
		return mode;

	if (mode == BOOT_MODE_EMMC)
		printf("bootmode: emmc\n");
	else if (mode == BOOT_MODE_SPI)
		printf("bootmode: spi\n");
	else
		printf("bootmode err: %d\n", mode);

	return 0;
}

static int get_rtc(void)
{
	int enable = kbi_i2c_read(REG_BOOT_EN_RTC);

	if (enable < 0)
		return enable;
	printf("boot rtc: %s\n", enable == 1 ? "enable" : "disable");

	return 0;
}

static int set_rtc(int enable)
{
	return kbi_i2c_write_checked(REG_BOOT_EN_RTC, enable);
}

static int get_dcin(void)
{
	int enable = kbi_i2c_read(REG_BOOT_EN_DCIN);

	if (enable < 0)
		return enable;
	printf("boot dcin: %s\n", enable == 1 ? "enable" : "disable");

	return 0;
}

static int set_dcin(int enable)
{
	return kbi_i2c_write_checked(REG_BOOT_EN_DCIN, enable);
}

static int get_switch_mac(void)
{
	int mode = kbi_i2c_read(REG_MAC_SWITCH);

	if (mode < 0)
		return mode;
	printf("switch mac from %d\n", mode);
	env_set("switch_mac", mode == 1 ? "1" : "0");

	return 0;
}

static int set_switch_mac(int mode)
{
	int ret;

	printf("set_switch_mac :%d\n", mode);
	ret = kbi_i2c_write_checked(REG_MAC_SWITCH, mode);
	if (!ret)
		env_set("switch_mac", mode == 1 ? "1" : "0");

	return ret;
}

static int get_key(void)
{
	int enable = kbi_i2c_read(REG_BOOT_EN_KEY);

	if (enable < 0)
		return enable;
	printf("boot key: %s\n", enable == 1 ? "enable" : "disable");

	return 0;
}

static int set_key(int enable)
{
	return kbi_i2c_write_checked(REG_BOOT_EN_KEY, enable);
}

static int get_forcereset_gpio(bool is_print)
{
	int enable = kbi_i2c_read(REG_BOOT_EN_GPIO);

	if (enable < 0)
		return enable;
	if (is_print)
		printf("gpio forcereset: %s\n",
		       enable & 0x02 ? "enable" : "disable");

	return enable;
}

static int get_gpio(bool is_print)
{
	int enable = kbi_i2c_read(REG_BOOT_EN_GPIO);

	if (enable < 0)
		return enable;
	if (is_print)
		printf("boot gpio: %s\n", enable & 0x01 ? "enable" : "disable");

	return enable;
}

static int set_gpio(int enable)
{
	return kbi_i2c_write_checked(REG_BOOT_EN_GPIO, enable);
}

static int get_boot_enable(int type)
{
	if (type == BOOT_EN_WOL)
		return get_wol(true) < 0 ? CMD_RET_FAILURE : 0;
	if (type == BOOT_EN_RTC)
		return get_rtc();
	if (type == BOOT_EN_DCIN)
		return get_dcin();
	if (type == BOOT_EN_KEY)
		return get_key();

	return get_gpio(true) < 0 ? CMD_RET_FAILURE : 0;
}

static int set_boot_enable(int type, int enable)
{
	int state;

	if (type == BOOT_EN_WOL) {
		state = get_wol(false);
		if (state < 0)
			return state;
		return set_wol(false, enable | (state & 0x02));
	}
	if (type == BOOT_EN_RTC)
		return set_rtc(enable);
	if (type == BOOT_EN_DCIN)
		return set_dcin(enable);
	if (type == BOOT_EN_KEY)
		return set_key(enable);

	state = get_gpio(false);
	if (state < 0)
		return state;

	return set_gpio(enable | (state & 0x02));
}

static int get_forcereset_enable(int type)
{
	if (type == FORCERESET_GPIO)
		return get_forcereset_gpio(true) < 0 ? CMD_RET_FAILURE : 0;
	if (type == FORCERESET_WOL)
		return get_forcereset_wol(true) < 0 ? CMD_RET_FAILURE : 0;

	printf("get forcereset err=%d\n", type);
	return CMD_RET_USAGE;
}

static int set_forcereset_enable(int type, int enable)
{
	int state;

	if (type == FORCERESET_GPIO) {
		state = get_forcereset_gpio(false);
		if (state < 0)
			return state;
		return set_gpio((state & 0x01) | (enable << 1));
	}
	if (type == FORCERESET_WOL) {
		state = get_forcereset_wol(false);
		if (state < 0)
			return state;
		return set_wol(false, (state & 0x01) | (enable << 1));
	}

	printf("set forcereset err=%d\n", type);
	return CMD_RET_USAGE;
}

static int get_led_mode(int type)
{
	int mode;

	if (type == LED_SYSTEM_OFF) {
		mode = kbi_i2c_read(REG_LED_SYSTEM_OFF_MODE);
		if (mode < 0)
			return mode;
		if (mode <= LED_HEARTBEAT_MODE)
			printf("led mode: %s  [systemoff]\n", led_mode_str[mode]);
		else
			printf("read led mode err\n");
	} else {
		mode = kbi_i2c_read(REG_LED_SYSTEM_ON_MODE);
		if (mode < 0)
			return mode;
		if (mode <= LED_HEARTBEAT_MODE)
			printf("led mode: %s  [systemon]\n", led_mode_str[mode]);
		else
			printf("read led mode err\n");
	}

	return 0;
}

static int set_led_mode(int type, int mode)
{
	if (type == LED_SYSTEM_OFF)
		return kbi_i2c_write_checked(REG_LED_SYSTEM_OFF_MODE, mode);
	if (type == LED_SYSTEM_ON)
		return kbi_i2c_write_checked(REG_LED_SYSTEM_ON_MODE, mode);

	return CMD_RET_USAGE;
}

static int do_kbi_init(struct cmd_tbl *cmdtp, int flag, int argc,
		       char *const argv[])
{
	return 0;
}

static int do_kbi_resetflag(struct cmd_tbl *cmdtp, int flag, int argc,
			    char *const argv[])
{
	if (argc < 2)
		return CMD_RET_USAGE;
	if (!strcmp(argv[1], "1"))
		return kbi_i2c_write_checked(REG_WOL_RESETFLAG, 1);
	if (!strcmp(argv[1], "0"))
		return kbi_i2c_write_checked(REG_WOL_RESETFLAG, 0);

	return CMD_RET_USAGE;
}

static int do_kbi_version(struct cmd_tbl *cmdtp, int flag, int argc,
			  char *const argv[])
{
	return get_version();
}

static int do_kbi_usid(struct cmd_tbl *cmdtp, int flag, int argc,
		       char *const argv[])
{
	if (argc == 2 && !strcmp(argv[1], "noprint")) {
		get_usid(0);
		return 0;
	}

	get_usid(1);
	return 0;
}

static int do_kbi_powerstate(struct cmd_tbl *cmdtp, int flag, int argc,
			     char *const argv[])
{
	return get_power_state();
}

static int do_kbi_ethmac(struct cmd_tbl *cmdtp, int flag, int argc,
			 char *const argv[])
{
	get_mac();
	return 0;
}

static int do_kbi_hwver(struct cmd_tbl *cmdtp, int flag, int argc,
			char *const argv[])
{
	return get_hw_version();
}

static int do_kbi_devid(struct cmd_tbl *cmdtp, int flag, int argc,
		char *const argv[])
{
	char id1, id2, id3;

	id1  = kbi_i2c_read(REG_DEV_ID1);
	id2  = kbi_i2c_read(REG_DEV_ID2);
	id3  = kbi_i2c_read(REG_DEV_ID3);

	printf("DEV ID: 0x%02x 0x%02x 0x%02x\n", id1, id2, id3);

	return 0;
}

static int do_kbi_switchmac(struct cmd_tbl *cmdtp, int flag, int argc,
			    char *const argv[])
{
	if (argc < 2)
		return CMD_RET_USAGE;

	if (!strcmp(argv[1], "w")) {
		if (argc < 3)
			return CMD_RET_USAGE;
		if (!strcmp(argv[2], "0"))
			return set_switch_mac(0);
		if (!strcmp(argv[2], "1"))
			return set_switch_mac(1);
		return CMD_RET_USAGE;
	}
	if (!strcmp(argv[1], "r"))
		return get_switch_mac();

	return CMD_RET_USAGE;
}

static int do_kbi_led(struct cmd_tbl *cmdtp, int flag, int argc,
		      char *const argv[])
{
	int type, ret = CMD_RET_USAGE;

	if (argc < 3)
		return CMD_RET_USAGE;

	if (!strcmp(argv[1], "systemoff"))
		type = LED_SYSTEM_OFF;
	else if (!strcmp(argv[1], "systemon"))
		type = LED_SYSTEM_ON;
	else
		return CMD_RET_USAGE;

	if (!strcmp(argv[2], "r"))
		return get_led_mode(type);
	if (strcmp(argv[2], "w") || argc < 4)
		return CMD_RET_USAGE;

	if (!strcmp(argv[3], "breathe"))
		ret = set_led_mode(type, LED_BREATHE_MODE);
	else if (!strcmp(argv[3], "heartbeat"))
		ret = set_led_mode(type, LED_HEARTBEAT_MODE);
	else if (!strcmp(argv[3], "on"))
		ret = set_led_mode(type, LED_ON_MODE);
	else if (!strcmp(argv[3], "off"))
		ret = set_led_mode(type, LED_OFF_MODE);

	return ret;
}

static int do_kbi_forcereset(struct cmd_tbl *cmdtp, int flag, int argc,
			     char *const argv[])
{
	int type;

	if (argc < 3)
		return CMD_RET_USAGE;

	if (!strcmp(argv[1], "wol"))
		type = FORCERESET_WOL;
	else if (!strcmp(argv[1], "gpio"))
		type = FORCERESET_GPIO;
	else
		return CMD_RET_USAGE;

	if (!strcmp(argv[2], "r"))
		return get_forcereset_enable(type);
	if (strcmp(argv[2], "w") || argc < 4)
		return CMD_RET_USAGE;
	if (!strcmp(argv[3], "1"))
		return set_forcereset_enable(type, 1);
	if (!strcmp(argv[3], "0"))
		return set_forcereset_enable(type, 0);

	return CMD_RET_USAGE;
}

static int do_kbi_wolreset(struct cmd_tbl *cmdtp, int flag, int argc,
			   char *const argv[])
{
	run_command("phyreg w 31 0xd8a", 0);
	run_command("phyreg w 16 0", 0);
	run_command("phyreg w 17 0x7fff", 0);
	run_command("phyreg w 19 0", 0);
	run_command("phyreg w 31 0", 0);

	run_command("phyreg w 31 0xd40", 0);
	run_command("phyreg w 22 0", 0);
	run_command("phyreg w 31 0", 0);

	return 0;
}

static int do_kbi_poweroff(struct cmd_tbl *cmdtp, int flag, int argc,
			   char *const argv[])
{
	int enable;
	int ret;

	printf("%s\n", __func__);
	enable = get_wol(false);
	if (enable < 0)
		return enable;
	if (enable & 0x03) {
		int ret = set_wol(true, enable);
		if (ret)
			return ret;
	}

	ret = kbi_i2c_write_checked(REG_POWER_OFF, 1);
	if (ret)
		return ret;

	/* The MCU powers the board off asynchronously.  Do not continue the
	 * preboot command sequence while waiting for the power rails to drop. */
	for (;;)
		mdelay(1000);
}

static int do_kbi_trigger(struct cmd_tbl *cmdtp, int flag, int argc,
			  char *const argv[])
{
	int type;

	if (argc < 3)
		return CMD_RET_USAGE;

	if (!strcmp(argv[1], "wol"))
		type = BOOT_EN_WOL;
	else if (!strcmp(argv[1], "rtc"))
		type = BOOT_EN_RTC;
	else if (!strcmp(argv[1], "dcin"))
		type = BOOT_EN_DCIN;
	else if (!strcmp(argv[1], "key"))
		type = BOOT_EN_KEY;
	else if (!strcmp(argv[1], "gpio"))
		type = BOOT_EN_GPIO;
	else
		return CMD_RET_USAGE;

	if (!strcmp(argv[2], "r"))
		return get_boot_enable(type);

	if (strcmp(argv[2], "w") || argc < 4)
		return CMD_RET_USAGE;
	if (strcmp(argv[3], "1") && strcmp(argv[3], "0"))
		return CMD_RET_USAGE;

	return set_boot_enable(type, !strcmp(argv[3], "1"));
}

static int do_kbi_bootmode(struct cmd_tbl *cmdtp, int flag, int argc,
			   char *const argv[])
{
	if (argc < 2)
		return CMD_RET_USAGE;
	if (!strcmp(argv[1], "w")) {
		if (argc < 3)
			return CMD_RET_USAGE;
		if (!strcmp(argv[2], "emmc"))
			return set_bootmode(BOOT_MODE_EMMC);
		if (!strcmp(argv[2], "spi"))
			return set_bootmode(BOOT_MODE_SPI);
		return CMD_RET_USAGE;
	}
	if (!strcmp(argv[1], "r"))
		return get_bootmode();

	return CMD_RET_USAGE;
}

static struct cmd_tbl cmd_kbi_sub[] = {
	U_BOOT_CMD_MKENT(init, 1, 1, do_kbi_init, "", ""),
	U_BOOT_CMD_MKENT(resetflag, 2, 1, do_kbi_resetflag, "", ""),
	U_BOOT_CMD_MKENT(usid, 2, 1, do_kbi_usid, "", ""),
	U_BOOT_CMD_MKENT(version, 1, 1, do_kbi_version, "", ""),
	U_BOOT_CMD_MKENT(powerstate, 1, 1, do_kbi_powerstate, "", ""),
	U_BOOT_CMD_MKENT(ethmac, 1, 1, do_kbi_ethmac, "", ""),
	U_BOOT_CMD_MKENT(hwver, 1, 1, do_kbi_hwver, "", ""),
	U_BOOT_CMD_MKENT(devid, 1, 1, do_kbi_devid, "", ""),
	U_BOOT_CMD_MKENT(poweroff, 1, 1, do_kbi_poweroff, "", ""),
	U_BOOT_CMD_MKENT(switchmac, 3, 1, do_kbi_switchmac, "", ""),
	U_BOOT_CMD_MKENT(led, 4, 1, do_kbi_led, "", ""),
	U_BOOT_CMD_MKENT(trigger, 4, 1, do_kbi_trigger, "", ""),
	U_BOOT_CMD_MKENT(bootmode, 3, 1, do_kbi_bootmode, "", ""),
	U_BOOT_CMD_MKENT(wolreset, 1, 1, do_kbi_wolreset, "", ""),
	U_BOOT_CMD_MKENT(forcereset, 4, 1, do_kbi_forcereset, "", ""),
};

static int do_kbi(struct cmd_tbl *cmdtp, int flag, int argc, char *const argv[])
{
	struct cmd_tbl *c;
	int ret;

	ret = kbi_get_dev(&kbi_mcu_dev);
	if (ret) {
		printf("kbi: cannot find Khadas MCU: %d\n", ret);
		return CMD_RET_FAILURE;
	}

	if (argc < 2)
		return CMD_RET_USAGE;

	argc--;
	argv++;

	c = find_cmd_tbl(argv[0], cmd_kbi_sub, ARRAY_SIZE(cmd_kbi_sub));
	if (!c)
		return CMD_RET_USAGE;

	return c->cmd(cmdtp, flag, argc, argv);
}

static char kbi_help_text[] =
	"[function] [mode] [write|read] <value>\n"
	"\n"
	"kbi version - read version information\n"
	"kbi usid - read usid information\n"
	"kbi powerstate - read power on state\n"
	"kbi poweroff - power off device\n"
	"kbi ethmac - read ethernet mac address\n"
	"kbi hwver - read board hardware version\n"
	"kbi devid - read device id\n"
	"\n"
	"kbi led [systemoff|systemon] w <off|on|breathe|heartbeat> - set led mode\n"
	"kbi led [systemoff|systemon] r - read led mode\n"
	"\n"
	"kbi forcereset [wol|gpio] w <0|1> - disable/enable force-reset\n"
	"kbi forcereset [wol|gpio] r - read state of force-reset\n"
	"[notice: the wol|gpio boot trigger must be enabled if you want to enable force-reset]\n"
	"\n"
	"kbi bootmode w <emmc|spi> - set bootmode to emmc or spi\n"
	"kbi bootmode r - read current bootmode\n"
	"\n"
	"kbi forcebootsd\n"
	"kbi wolreset\n"
	"\n"
	"kbi trigger [wol|rtc|dcin|key|gpio] w <0|1> - disable/enable boot trigger\n"
	"kbi trigger [wol|rtc|dcin|key|gpio] r - read mode of a boot trigger";

U_BOOT_CMD(kbi, 6, 1, do_kbi,
	   "Khadas Bootloader Instructions sub-system",
	   kbi_help_text);
