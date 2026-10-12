// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <clk.h>
#include <dm.h>
#include <malloc.h>
#include <regmap.h>
#include <errno.h>
#include <asm/io.h>
#include <reset.h>
#include <bitfield.h>
#include <generic-phy.h>
#include <linux/delay.h>
#include <linux/printk.h>
#include <dm/device_compat.h>
#if CONFIG_IS_ENABLED(SECURE_POWER_CONTROL)
#include <asm/amlogic/arch/pwr_ctrl.h>
#endif

#include <linux/bitops.h>
#include <linux/compat.h>
#include <linux/bitfield.h>

#define usleep_range(a, b) udelay(a)

#define PCIE_RESET_DELAY	10

enum pcie_phy_type {
	NORMAL_PHY,
	COMBO_PHY,
};

enum pcie_phy_id {
	PHY_A9,
};

struct aml_phy_pdata {
	enum pcie_phy_id id;
	void __iomem *combo_reg;
	u32 combo_sel_val;

	int (*phy_init)(struct phy *phy);
};

struct aml_pcie_phy_priv {
	struct udevice		*dev;
	struct regmap		*regmap;
#if CONFIG_IS_ENABLED(CLK)
	struct clk		phy_clk;
	struct clk		apb_clk;
#endif
	struct reset_ctl_bulk	resets;
	u32 pd_id; /* power domain ID */
	u32 trim_reg;
	u32 pll_setting_number;
	u32 num_lanes;
	u32 port_num;
};

static int amlogic_pcie_phy_do_pll_set(struct aml_pcie_phy_priv *priv, int cnt)
{
	struct udevice *dev = priv->dev;
	u32 reg[2], val;
	char pll_config[32];
	int ret;

	ret = snprintf(pll_config, sizeof(pll_config), "phy_pll_setting_%d", cnt);
	if (ret < 0)
		return ret;

	ret = dev_read_u32_array(dev, pll_config, reg, ARRAY_SIZE(reg));
	if (ret) {
		dev_err(dev, "amlogic phy pll setting read failed\n");
		return ret;
	}

	if (reg[0] != 0x017c && reg[0] != 0x117c) {
		ret = regmap_write(priv->regmap, reg[0], reg[1]);
		if (ret)
			return ret;
		usleep_range(50, 100);
	} else {
		ret = regmap_read_poll_timeout(priv->regmap, reg[0], val,
					       (val & reg[1]), 1, 10000);
		if (ret)
			dev_err(dev, "aml pcie phy pll lock failed\n");
		else
			dev_dbg(dev, "aml pcie phy pll locked\n");
	}

	dev_dbg(dev, "aml pcie phy pll cnt=%d, reg[0]=0x%x, reg[1]=0x%x\n",
			cnt, reg[0], reg[1]);

	return ret;
}

static int amlogic_pcie_phy_trim(struct aml_pcie_phy_priv *priv)
{
	struct udevice *dev = priv->dev;
	u32 val = 0;
	int offset = 0;
	int ret = 0;

	if (!priv->trim_reg)
		return 0;

	val = readl(priv->trim_reg);
	dev_dbg(dev, "efuse val = 0x%x\n", val);
	dev_dbg(dev, "boost = 0x%x\n", (u32)((val & GENMASK(11, 7)) >> 7));

	if (priv->num_lanes == 1 && priv->port_num == 2) {
		dev_dbg(dev, "pdio = 0x%x\n", (u32)(val & GENMASK(2, 0)));
		dev_dbg(dev, "puio = 0x%x\n", (u32)((val & GENMASK(5, 3)) >> 3));
		dev_dbg(dev, "dcha = 0x%x\n", (u32)((val & GENMASK(16, 13)) >> 13));

		/* boost */
		if (val & BIT(12)) {
			ret = regmap_update_bits(priv->regmap,
						 0x3c, GENMASK(20, 16),
						 ((val & GENMASK(11, 7)) >> 7));
			if (ret)
				return ret;
		}

		if (val & BIT(6)) {
			/* puio */
			ret = regmap_update_bits(priv->regmap,
						 0x3c, GENMASK(14, 12),
						 ((val & GENMASK(5, 3)) >> 3));
			if (ret)
				return ret;

			/* pdio */
			ret = regmap_update_bits(priv->regmap,
						 0x3c, GENMASK(10, 8),
						 val & GENMASK(2, 0));
			if (ret)
				return ret;
		}

		/* dcha */
		if (val & BIT(17)) {
			ret = regmap_update_bits(priv->regmap,
						 0x7c, GENMASK(7, 4),
						 ((val & GENMASK(16, 13)) >> 13));
			if (ret)
				return ret;

			ret = regmap_update_bits(priv->regmap,
						 0x80, GENMASK(7, 4),
						 ((val & GENMASK(16, 13)) >> 13));
			if (ret)
				return ret;
		}
	} else {
		dev_dbg(dev, "u3 tx = 0x%x\n", (u32)((val & GENMASK(21, 18)) >> 18));
		dev_dbg(dev, "u3 rx = 0x%x\n", (u32)((val & GENMASK(26, 23)) >> 23));
		if (priv->port_num == 1)
			offset = 0x1000;

		/* boost */
		if (val & BIT(12)) {
			ret = regmap_update_bits(priv->regmap,
						 0x44 + offset, GENMASK(24, 20),
						 ((val & GENMASK(11, 7)) >> 7));
			if (ret)
				return ret;
		}

		/* TX */
		if (val & BIT(22)) {
			ret = regmap_update_bits(priv->regmap,
						 0x44 + offset, GENMASK(31, 28),
						 ((val & GENMASK(21, 18)) >> 18));
			if (ret)
				return ret;
		}

		/* RX */
		if (val & BIT(27)) {
			ret = regmap_update_bits(priv->regmap,
						 0x7c + offset, GENMASK(7, 4),
						 ((val & GENMASK(26, 23)) >> 23));
			if (ret)
				return ret;

			ret = regmap_update_bits(priv->regmap,
						 0x80 + offset, GENMASK(7, 4),
						 ((val & GENMASK(26, 23)) >> 23));
			if (ret)
				return ret;

			ret = regmap_update_bits(priv->regmap,
						 0x84 + offset, GENMASK(7, 4),
						 ((val & GENMASK(26, 23)) >> 23));
			if (ret)
				return ret;
		}
	}

	return ret;
}

static int amlogic_pcie_phy_a9_init(struct phy *phy)
{
	struct aml_phy_pdata *pdata =
		(struct aml_phy_pdata *)dev_get_driver_data(phy->dev);
	struct aml_pcie_phy_priv *priv = dev_get_priv(phy->dev);
	struct udevice *dev = priv->dev;
	int ret = 0;
	int i = 0;

	dev_dbg(dev, "%s\n", __func__);

	/* phy init */
	if (priv->num_lanes == 1) {
		/* set x1 */
		ret = regmap_update_bits(priv->regmap, 0x0, BIT(0), 1);
		if (ret)
			return ret;

		/* close fast_sim */
		ret = regmap_update_bits(priv->regmap, 0x1b8, BIT(21), 0);
		if (ret)
			return ret;

		/* phy1 and controller B */
		if (priv->port_num == 1) {
			ret = regmap_update_bits(priv->regmap, 0x1000, BIT(0), 1);
			if (ret)
				return ret;

			/* phy1 set eq */
			ret = regmap_update_bits(priv->regmap, 0x1050, GENMASK(9, 5), 0);
			if (ret)
				return ret;

			ret = regmap_write(priv->regmap, 0x1084, 0xFF951071);
			if (ret)
				return ret;

			/* set sqh */
			ret = regmap_write(priv->regmap, 0x1064, 0x7200);
			if (ret)
				return ret;

			ret = regmap_update_bits(priv->regmap, 0x105c, BIT(20), 1);
			if (ret)
				return ret;

			ret = regmap_update_bits(priv->regmap, 0x1054, BIT(5), 1);
			if (ret)
				return ret;

			ret = regmap_update_bits(priv->regmap, 0x105c, BIT(20), 0);
			if (ret)
				return ret;
		}
	} else {
		ret = regmap_write(priv->regmap, 0x84, 0xFF951071);
		if (ret)
			return ret;
	}

	if (priv->port_num != 1) {
		/* phy0, 2 set eq */
		ret = regmap_update_bits(priv->regmap, 0x50, GENMASK(9, 5), 0);
		if (ret)
			return ret;

		/* set sqh */
		ret = regmap_write(priv->regmap, 0x64, 0x7200);
		if (ret)
			return ret;

		ret = regmap_update_bits(priv->regmap, 0x5c, BIT(20), 1);
		if (ret)
			return ret;

		ret = regmap_update_bits(priv->regmap, 0x54, BIT(5), 1);
		if (ret)
			return ret;

		ret = regmap_update_bits(priv->regmap, 0x5c, BIT(20), 0);
		if (ret)
			return ret;
	}

	if (priv->num_lanes == 1 && priv->port_num == 2) {
		if (!pdata->combo_reg)
			return -EINVAL;
		writel(pdata->combo_sel_val, pdata->combo_reg);
		dev_info(dev, "PCIe comb phy sel: 0x%x\n", readl(pdata->combo_reg));

		/* phy2 close gen1 dfe */
		ret = regmap_write(priv->regmap, 0x90, 0x54154268);
		if (ret)
			return ret;

		/* phy2 close gen2 dfe */
		ret = regmap_write(priv->regmap, 0x94, 0x54144268);
		if (ret)
			return ret;
	}

	amlogic_pcie_phy_trim(priv);

	for (i = 1; i <= priv->pll_setting_number; i++)
		ret = amlogic_pcie_phy_do_pll_set(priv, i);

	return ret;
}

static struct aml_phy_pdata a9_pdata = {
	.id = PHY_A9,
	.combo_reg = (void __iomem *)0xfe0086e0,
	.combo_sel_val = 0x1,
	.phy_init = amlogic_pcie_phy_a9_init,
};

static int amlogic_pcie_phy_init(struct phy *phy)
{
	struct aml_phy_pdata *pdata =
		(struct aml_phy_pdata *)dev_get_driver_data(phy->dev);
	struct aml_pcie_phy_priv *priv = dev_get_priv(phy->dev);
	int ret;

	ret = clk_enable(&priv->phy_clk);
	if (ret)
		return ret;

	ret = clk_enable(&priv->apb_clk);
	if (ret)
		return ret;

	ret = reset_assert_bulk(&priv->resets);
	if (ret)
		return ret;

	udelay(PCIE_RESET_DELAY);

	ret = reset_deassert_bulk(&priv->resets);
	if (ret)
		return ret;

	udelay(PCIE_RESET_DELAY);

	ret = pdata->phy_init(phy);
	if (ret)
		clk_disable(&priv->phy_clk);

	return ret;
}

static int amlogic_pcie_phy_exit(struct phy *phy)
{
	struct aml_pcie_phy_priv *priv = dev_get_priv(phy->dev);
	int ret;

	ret = reset_assert_bulk(&priv->resets);
	if (ret)
		return ret;

	clk_disable(&priv->phy_clk);
	clk_disable(&priv->apb_clk);

	return 0;
}

static int amlogic_pcie_phy_power_on(struct phy *phy)
{
	return 0;
}

static int amlogic_pcie_phy_power_off(struct phy *phy)
{
	struct aml_pcie_phy_priv *priv = dev_get_priv(phy->dev);
	int ret;

	ret = reset_assert_bulk(&priv->resets);
	if (ret)
		return ret;

	clk_disable(&priv->phy_clk);
	clk_disable(&priv->apb_clk);

	return 0;
}

static int amlogic_pcie_phy_reset(struct phy *phy)
{
	return 0;
}

int amlogic_pcie_phy_probe(struct udevice *dev)
{
	struct aml_pcie_phy_priv *priv = dev_get_priv(dev);
	int ret;

	ret = regmap_init_mem(dev_ofnode(dev), &priv->regmap);
	if (ret)
		return ret;

	if (CONFIG_IS_ENABLED(SECURE_POWER_CONTROL)) {
		if (!dev_read_u32(dev, "pd-id", &priv->pd_id)) {
			pwr_ctrl_psci_smc(priv->pd_id, true);
			dev_info(dev, "enabled power domain %d\n", priv->pd_id);
		}
	}

#if CONFIG_IS_ENABLED(CLK)
	ret = clk_get_by_name(dev, "pcie_phy", &priv->phy_clk);
	if (ret && ret != -ENODATA) {
		dev_err(dev, "failed to get pcie_phy clk (ret=%d)\n", ret);
		return ret;
	}

	ret = clk_get_by_name(dev, "pcie_apb_bus", &priv->apb_clk);
	if (ret && ret != -ENODATA) {
		dev_err(dev, "failed to get pcie_apb_bus clk (ret=%d)\n", ret);
		return ret;
	}
#endif
	ret = reset_get_bulk(dev, &priv->resets);
	if (ret && ret != -ENODATA && ret != -ENOTSUPP) {
		dev_err(dev, "failed to get resets (ret=%d)\n", ret);
		return ret;
	}

	ret = dev_read_u32(dev, "trim-reg", &priv->trim_reg);
	if (ret < 0) {
		dev_err(dev, "failed to get trim-reg\n");
		return ret;
	}

	ret = dev_read_u32(dev, "num-lanes", &priv->num_lanes);
	if (ret < 0) {
		dev_err(dev, "failed to get num-lanes\n");
		return ret;
	}

	ret = dev_read_u32(dev, "port-num", &priv->port_num);
	if (ret < 0) {
		dev_err(dev, "failed to get port-num\n");
		return ret;
	}

	ret = dev_read_u32(dev, "pll_setting_number",
				&priv->pll_setting_number);
	if (ret)
		return ret;

	priv->dev = dev;

	return 0;
}

struct phy_ops amlogic_pcie_phy_ops = {
	.init = amlogic_pcie_phy_init,
	.exit = amlogic_pcie_phy_exit,
	.power_on = amlogic_pcie_phy_power_on,
	.power_off = amlogic_pcie_phy_power_off,
	.reset = amlogic_pcie_phy_reset,
};

static const struct udevice_id amlogic_pcie_phy_ids[] = {
	{
		.compatible = "amlogic,a9-pcie-phy",
		.data = (ulong)&a9_pdata,
	},
	{ }
};

U_BOOT_DRIVER(amlogic_pcie_phy) = {
	.name = "amlogic_pcie_phy",
	.id = UCLASS_PHY,
	.of_match = amlogic_pcie_phy_ids,
	.probe = amlogic_pcie_phy_probe,
	.ops = &amlogic_pcie_phy_ops,
	.priv_auto = sizeof(struct aml_pcie_phy_priv),
};
