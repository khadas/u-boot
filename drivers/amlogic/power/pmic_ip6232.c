// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2026 Amlogic, Inc. All rights reserved.
 *
 * Injoinic IP6232 PMIC bringup driver for u-boot.
 * Only the boot reason interface is exported, used to enter android
 * off mode charging when the pmic woke up from a usb insert.
 */

#include <stdio.h>
#include <errno.h>
#include <i2c.h>
#include <linux/bitops.h>
#include <amlogic/aml_pmic.h>

/* by402 pmic ip6232 on i2c2 (I2C C, GPIOAO_6/7) */
#define IP6232_I2C_BUS_NUM		2
#define IP6232_I2C_ADDR			0x30
#define IP6232_I2C_ADDR_LEN		1

#define IP6232_REG_PAGE_SEL		0xff
#define IP6232_PAGE_LOW			0x00
#define IP6232_REG_WAKEUP_FLAG0		0x33
#define IP6232_USB_BOOT_FLAG		BIT(2)

#define IP6232_LOG "[IP6232] "

static struct udevice *ip6232_dev;

static int ip6232_get_dev(struct udevice **dev)
{
	int ret;

	if (ip6232_dev) {
		*dev = ip6232_dev;
		return 0;
	}

	ret = i2c_get_chip_for_busnum(IP6232_I2C_BUS_NUM, IP6232_I2C_ADDR,
				      IP6232_I2C_ADDR_LEN, &ip6232_dev);
	if (ret) {
		printf(IP6232_LOG "cannot find pmic on i2c%d addr 0x%02x\n",
		       IP6232_I2C_BUS_NUM, IP6232_I2C_ADDR);
		return ret;
	}

	*dev = ip6232_dev;
	return 0;
}

int ip6232_power_init(void)
{
	struct udevice *dev;
	u8 page = IP6232_PAGE_LOW;
	int ret;

	ret = ip6232_get_dev(&dev);
	if (ret)
		return ret;

	ret = dm_i2c_write(dev, IP6232_REG_PAGE_SEL, &page, 1);
	if (ret)
		printf(IP6232_LOG "i2c write page sel fail %d\n", ret);

	return ret;
}

int ip6232_get_usb_boot(int *usb_boot)
{
	struct udevice *dev;
	u8 val, clr;
	int ret;

	if (!usb_boot)
		return -EINVAL;

	ret = ip6232_get_dev(&dev);
	if (ret)
		return ret;

	ret = dm_i2c_read(dev, IP6232_REG_WAKEUP_FLAG0, &val, 1);
	if (ret) {
		printf(IP6232_LOG "i2c read wakeup flag fail %d\n", ret);
		return ret;
	}

	*usb_boot = !!(val & IP6232_USB_BOOT_FLAG);
	printf(IP6232_LOG "wakeup_flag0:0x%02x usb_boot:%d\n", val, *usb_boot);

	if (*usb_boot) {
		/* wakeup flag0 is W1C, clear the usb insert flag we consumed */
		clr = IP6232_USB_BOOT_FLAG;
		ret = dm_i2c_write(dev, IP6232_REG_WAKEUP_FLAG0, &clr, 1);
		if (ret)
			printf(IP6232_LOG "clear usb boot flag fail %d\n", ret);
	}

	return 0;
}
