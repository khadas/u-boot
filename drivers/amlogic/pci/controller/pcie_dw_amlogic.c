// SPDX-License-Identifier: GPL-2.0+
/*
 * Amlogic DesignWare based PCIe host controller driver
 *
 * Copyright (c) 2021 BayLibre, SAS
 * Author: Neil Armstrong <narmstrong@baylibre.com>
 *
 * Based on pcie_dw_rockchip.c
 * Copyright (c) 2021 Rockchip, Inc.
 */

#include <clk.h>
#include <dm.h>
#include <generic-phy.h>
#include <pci.h>
#include <power-domain.h>
#include <reset.h>
#include <syscon.h>
#include <asm/global_data.h>
#include <asm/io.h>
#include <asm-generic/gpio.h>
#include <dm/device_compat.h>
#include <linux/iopoll.h>
#include <linux/delay.h>
#include <linux/log2.h>
#include <linux/bitfield.h>
#if CONFIG_IS_ENABLED(SECURE_POWER_CONTROL)
#include <asm/amlogic/arch/pwr_ctrl.h>
#endif

#include "../../../pci/pcie_dw_common.h"

DECLARE_GLOBAL_DATA_PTR;

/**
 * struct amlogic_pcie - Amlogic DW PCIe controller state
 *
 * @dw: The common PCIe DW structure
 * @aml_cfg_base: The base address of vendor regs
 * @mac_clk
 * @tl_clk
 * @pp_clk
 * @rsts
 * @rst_gpio: The #PERST signal for slot
 * @phy
 */
struct amlogic_pcie {
	/* Must be first member of the struct */
	struct pcie_dw dw;
	void __iomem *aml_cfg_base;
	struct clk mac_clk;
	struct clk tl_clk;
	struct clk pp_clk;
	struct reset_ctl_bulk rsts;
	struct gpio_desc rst_gpio;
	struct phy phy;
	u32 pd_id; /* power domain ID */

	u32 max_link_speed;
	u32 num_lanes;
};

/* PCIe specific config registers */
#define CNTL_REGISTER_0			0x0
#define  APP_LTSSM_ENABLE		BIT(14)
#define  RC_MODE			0x4
#define  RC_MODE_MASK			GENMASK(8, 5)

#define CNTL_REGISTER_30		0x78
#define  IS_SMLH_LINK_UP(x)		(((x) >> 10) & 0x1)
#define  IS_RDLH_LINK_UP(x)		(((x) >> 12) & 0x1)
#define  IS_LTSSM_UP(x)			(((x) & 0x3f) == 0x11)

#define PCIE_RESET_DELAY		500
#define WAIT_LINKUP_TIMEOUT		50000

/* Max_Payload_Size */
#define PCI_EXP_DEVCTL_PAYLOAD		0x00e0
#define PCIE_CAP_MAX_PAYLOAD_SIZE(x)	((x) << 5)
#define PCIE_CAP_MAX_READ_REQ_SIZE(x)	((x) << 12)

#define MAX_PAYLOAD_SIZE		128
#define MAX_READ_REQ_SIZE		256

#define PCI_SPEED_UNKNOWN 0
#define PCIE_SPEED_2_5GT 1
#define PCIE_SPEED_5_0GT 2
#define PCIE_SPEED_8_0GT 3
static const unsigned char pcie_link_speed[] = {
	PCI_SPEED_UNKNOWN,		/* 0 */
	PCIE_SPEED_2_5GT,		/* 1 */
	PCIE_SPEED_5_0GT,		/* 2 */
	PCIE_SPEED_8_0GT,		/* 3 */
};

enum pcie_data_rate {
	PCIE_GEN1,
	PCIE_GEN2,
	PCIE_GEN3,
	PCIE_GEN4
};

/* Parameters for the waiting for #perst signal */
#define PERST_WAIT_US			100000

static inline u32 amlogic_cfg_readl(struct amlogic_pcie *priv, u32 reg)
{
	return readl(priv->aml_cfg_base + reg);
}

static inline void amlogic_cfg_writel(struct amlogic_pcie *priv, u32 val, u32 reg)
{
	writel(val, priv->aml_cfg_base + reg);
}

static inline void amlogic_pcie_writel_dbi(struct amlogic_pcie *priv, u32 reg, u32 val)
{
	writel(val, priv->dw.dbi_base + reg);
}

static inline u32 amlogic_pcie_readl_dbi(struct amlogic_pcie *priv, u32 reg)
{
	return readl(priv->dw.dbi_base + reg);
}

static u8 amlogic_pcie_find_next_cap(struct udevice *dev, u8 cap_ptr,
				     u8 cap)
{
	struct amlogic_pcie *priv = dev_get_priv(dev);
	u8 cap_id, next_cap_ptr;
	u16 reg;

	if (!cap_ptr)
		return 0;

	reg = (u16)amlogic_pcie_readl_dbi(priv, cap_ptr);
	cap_id = (reg & 0x00ff);

	if (cap_id > PCI_CAP_ID_MAX)
		return 0;

	if (cap_id == cap)
		return cap_ptr;

	next_cap_ptr = (reg & 0xff00) >> 8;
	return amlogic_pcie_find_next_cap(dev, next_cap_ptr, cap);
}

static u8 amlogic_pcie_find_capability(struct udevice *dev, u8 cap)
{
	struct amlogic_pcie *priv = dev_get_priv(dev);
	u8 next_cap_ptr;
	u16 reg;

	reg = (u16)amlogic_pcie_readl_dbi(priv, PCI_CAPABILITY_LIST);
	next_cap_ptr = (reg & 0x00ff);

	return amlogic_pcie_find_next_cap(dev, next_cap_ptr, cap);
}

static void amlogic_pcie_link_set_max_speed(struct amlogic_pcie *priv)
{
	u32 cap, ctrl2, link_speed;
	u16 offset = amlogic_pcie_find_capability(priv->dw.dev, PCI_CAP_ID_EXP);

	cap = amlogic_pcie_readl_dbi(priv, offset + PCI_EXP_LNKCAP);

	if (priv->max_link_speed < 1)
		return;

	ctrl2 = amlogic_pcie_readl_dbi(priv, offset + PCI_EXP_LNKCTL2);
	ctrl2 &= ~PCI_EXP_LNKCTL2_TLS;

	switch (pcie_link_speed[priv->max_link_speed]) {
	case PCIE_SPEED_2_5GT:
		link_speed = PCI_EXP_LNKCTL2_TLS_2_5GT;
		break;
	case PCIE_SPEED_5_0GT:
		link_speed = PCI_EXP_LNKCTL2_TLS_5_0GT;
		break;
	case PCIE_SPEED_8_0GT:
		link_speed = PCI_EXP_LNKCTL2_TLS_8_0GT;
		break;
	default:
		/* Use hardware capability */
		link_speed = FIELD_GET(PCI_EXP_LNKCAP_SLS, cap);
		ctrl2 &= ~0x20;
		break;
	}

	amlogic_pcie_writel_dbi(priv, offset + PCI_EXP_LNKCTL2, ctrl2 | link_speed);

	cap &= ~((u32)PCI_EXP_LNKCAP_SLS);
	amlogic_pcie_writel_dbi(priv, offset + PCI_EXP_LNKCAP, cap | link_speed);
}

/**
 * amlogic_pcie_configure() - Configure link
 *
 * @amlogic_pcie: Pointer to the PCI controller state
 *
 * Configure the link mode and width
 */
static void amlogic_pcie_configure(struct amlogic_pcie *priv)
{
	u32 lwsc, plc;

	amlogic_pcie_link_set_max_speed(priv);

	if (!priv->num_lanes)
		return;

	dw_pcie_dbi_write_enable(&priv->dw, true);

	/* Set the number of lanes */
	plc = amlogic_pcie_readl_dbi(priv, PCIE_PORT_LINK_CONTROL);
	plc &= ~PORT_LINK_FAST_LINK_MODE;
	plc &= ~PORT_LINK_MODE_MASK;

	/* Set link width speed control register */
	lwsc = amlogic_pcie_readl_dbi(priv, PCIE_LINK_WIDTH_SPEED_CONTROL);
	lwsc &= ~PORT_LOGIC_LINK_WIDTH_MASK;
	lwsc |= PORT_LOGIC_LINK_WIDTH_1_LANES;
	switch (priv->num_lanes) {
	case 1:
		plc |= PORT_LINK_MODE_1_LANES;
		break;
	case 2:
		plc |= PORT_LINK_MODE_2_LANES;
		break;
	case 4:
		plc |= PORT_LINK_MODE_4_LANES;
		break;
	case 8:
		plc |= PORT_LINK_MODE_8_LANES;
		break;
	default:
		dev_err(priv->dw.dev, "num-lanes %u: invalid value\n", priv->num_lanes);
		return;
	}

	plc |= PORT_LINK_DLL_LINK_EN;
	amlogic_pcie_writel_dbi(priv, PCIE_PORT_LINK_CONTROL, plc);

	amlogic_pcie_writel_dbi(priv, PCIE_LINK_WIDTH_SPEED_CONTROL, lwsc);

	dw_pcie_dbi_write_enable(&priv->dw, false);
}

static inline void amlogic_pcie_enable_ltssm(struct amlogic_pcie *priv)
{
	u32 val;

	val = amlogic_cfg_readl(priv, CNTL_REGISTER_0);
	val |= APP_LTSSM_ENABLE;
	amlogic_cfg_writel(priv, val, CNTL_REGISTER_0);
}

static inline void amlogic_pcie_disable_ltssm(struct amlogic_pcie *priv)
{
	u32 val;

	val = amlogic_cfg_readl(priv, CNTL_REGISTER_0);
	val &= ~APP_LTSSM_ENABLE;
	amlogic_cfg_writel(priv, val, CNTL_REGISTER_0);
}

static int amlogic_pcie_wait_link_up(struct amlogic_pcie *priv)
{
	u32 cnt = 0;
	u32 state12, smlh_up, ltssm_up, rdlh_up;

	do {
		state12 = amlogic_cfg_readl(priv, CNTL_REGISTER_30);
		smlh_up = IS_SMLH_LINK_UP(state12);
		rdlh_up = IS_RDLH_LINK_UP(state12);
		ltssm_up = IS_LTSSM_UP(state12);

		if (smlh_up)
			debug("%s: smlh_link_up is on\n", __func__);
		if (rdlh_up)
			debug("%s: rdlh_link_up is on\n", __func__);
		if (ltssm_up)
			debug("%s: ltssm_up is on\n", __func__);

		if (smlh_up && rdlh_up && ltssm_up)
			return 0;

		cnt++;

		udelay(10);
	} while (cnt < WAIT_LINKUP_TIMEOUT);

	printf("%s: error: wait linkup timeout\n", __func__);
	return -EIO;
}

/**
 * amlogic_pcie_link_up() - Wait for the link to come up
 *
 * @amlogic_pcie: Pointer to the PCI controller state
 * @cap_speed: Desired link speed
 *
 * Return: 1 (true) for active line and negative (false) for no link (timeout)
 */
static int amlogic_pcie_link_up(struct amlogic_pcie *priv, u32 cap_speed)
{
	/* DW link configurations */
	amlogic_pcie_configure(priv);

	/* Reset the device */
	if (dm_gpio_is_valid(&priv->rst_gpio)) {
		dm_gpio_set_value(&priv->rst_gpio, 1);
		/*
		 * Minimal is 100ms from spec but we see
		 * some wired devices need much more, such as 600ms.
		 * Add a enough delay to cover all cases.
		 */
		udelay(PERST_WAIT_US);
		dm_gpio_set_value(&priv->rst_gpio, 0);
	}

	/* Enable LTSSM */
	amlogic_pcie_enable_ltssm(priv);

	return amlogic_pcie_wait_link_up(priv);
}

static int amlogic_size_to_payload(int size)
{
	/*
	 * dwc supports 2^(val+7) payload size, which val is 0~5 default to 1.
	 * So if input size is not 2^order alignment or less than 2^7 or bigger
	 * than 2^12, just set to default size 2^(1+7).
	 */
	if (!is_power_of_2(size) || size < 128 || size > 4096) {
		debug("%s: payload size %d, set to default 256\n", __func__, size);
		return 1;
	}

	return fls(size) - 8;
}

static void amlogic_set_max_payload(struct amlogic_pcie *priv, int size)
{
	u32 val;
	u16 offset = amlogic_pcie_find_capability(priv->dw.dev, PCI_CAP_ID_EXP);
	int max_payload_size = amlogic_size_to_payload(size);

	dw_pcie_dbi_write_enable(&priv->dw, true);

	val = amlogic_pcie_readl_dbi(priv, offset + PCI_EXP_DEVCTL);
	val &= ~PCI_EXP_DEVCTL_PAYLOAD;
	amlogic_pcie_writel_dbi(priv, offset + PCI_EXP_DEVCTL, val);

	val = amlogic_pcie_readl_dbi(priv, offset + PCI_EXP_DEVCTL);
	val |= PCIE_CAP_MAX_PAYLOAD_SIZE(max_payload_size);
	amlogic_pcie_writel_dbi(priv, offset + PCI_EXP_DEVCTL, val);

	dw_pcie_dbi_write_enable(&priv->dw, false);
}

static void amlogic_set_max_rd_req_size(struct amlogic_pcie *priv, int size)
{
	u32 val;
	u16 offset = amlogic_pcie_find_capability(priv->dw.dev, PCI_CAP_ID_EXP);
	int max_rd_req_size = amlogic_size_to_payload(size);

	dw_pcie_dbi_write_enable(&priv->dw, true);

	val = amlogic_pcie_readl_dbi(priv, offset + PCI_EXP_DEVCTL);
	val &= ~PCI_EXP_DEVCTL_PAYLOAD;
	amlogic_pcie_writel_dbi(priv, offset + PCI_EXP_DEVCTL, val);

	val = amlogic_pcie_readl_dbi(priv, offset + PCI_EXP_DEVCTL);
	val |= PCIE_CAP_MAX_READ_REQ_SIZE(max_rd_req_size);
	amlogic_pcie_writel_dbi(priv, offset + PCI_EXP_DEVCTL, val);

	dw_pcie_dbi_write_enable(&priv->dw, false);
}

static int amlogic_pcie_init_port(struct udevice *dev)
{
	int ret;
	struct amlogic_pcie *priv = dev_get_priv(dev);
	u32 val;

	ret = reset_assert_bulk(&priv->rsts);
	if (ret) {
		dev_err(dev, "failed to assert resets (ret=%d)\n", ret);
		return ret;
	}

	udelay(PCIE_RESET_DELAY);

	ret = reset_deassert_bulk(&priv->rsts);
	if (ret) {
		dev_err(dev, "failed to deassert resets (ret=%d)\n", ret);
		return ret;
	}

	udelay(PCIE_RESET_DELAY);

	ret = generic_phy_init(&priv->phy);
	if (ret) {
		dev_err(dev, "failed to init phy (ret=%d)\n", ret);
		return ret;
	}

	ret = generic_phy_power_on(&priv->phy);
	if (ret) {
		dev_err(dev, "failed to power on phy (ret=%d)\n", ret);
		goto err_exit_phy;
	}

	ret = generic_phy_reset(&priv->phy);
	if (ret) {
		dev_err(dev, "failed to reset phy (ret=%d)\n", ret);
		goto err_exit_phy;
	}

	val = amlogic_cfg_readl(priv, CNTL_REGISTER_0);
	val &= ~RC_MODE_MASK;
	val |= FIELD_PREP(RC_MODE_MASK, RC_MODE);
	amlogic_cfg_writel(priv, val, CNTL_REGISTER_0);

	amlogic_set_max_payload(priv, MAX_PAYLOAD_SIZE);
	amlogic_set_max_rd_req_size(priv, MAX_READ_REQ_SIZE);

	pcie_dw_setup_host(&priv->dw);

	amlogic_pcie_link_up(priv, LINK_SPEED_GEN_3);

	return 0;

err_exit_phy:
	generic_phy_exit(&priv->phy);

	return ret;
}

#if CONFIG_IS_ENABLED(CLK)
static int amlogic_pcie_enable_clocks(struct udevice *dev)
{
	struct amlogic_pcie *priv = dev_get_priv(dev);
	int ret;

	ret = clk_enable(&priv->mac_clk);
	if (ret) {
		dev_err(dev, "failed to enable pcie_mac_clk (ret=%d)\n", ret);
		return ret;
	}

	ret = clk_enable(&priv->tl_clk);
	if (ret) {
		dev_err(dev, "failed to enable pcie_tl_clk (ret=%d)\n", ret);
		return ret;
	}

	ret = clk_enable(&priv->pp_clk);
	if (ret) {
		dev_err(dev, "failed to enable pp_clk (ret=%d)\n", ret);
		return ret;
	}

	return 0;
}
#endif

static int amlogic_pcie_parse_dt(struct udevice *dev)
{
	struct amlogic_pcie *priv = dev_get_priv(dev);
	int ret;

	/* Get the controller base address */
	priv->dw.dbi_base = (void *)dev_read_addr_name(dev, "dbi");
	if ((fdt_addr_t)priv->dw.dbi_base == FDT_ADDR_T_NONE) {
		dev_err(dev, "failed to get dbi_base address\n");
		return -EINVAL;
	}

	dev_dbg(dev, "DW DBI address is 0x%p\n", priv->dw.dbi_base);

	/* Get the config space base address and size */
	priv->dw.cfg_base = (void *)dev_read_addr_size_name(dev, "config",
							    &priv->dw.cfg_size);
	if ((fdt_addr_t)priv->dw.cfg_base == FDT_ADDR_T_NONE) {
		dev_err(dev, "failed to get cfg_base address\n");
		return -EINVAL;
	}

	dev_dbg(dev, "DW CONFIG address is 0x%p\n", priv->dw.cfg_base);

	/* Get the amlogic cfg address */
	priv->aml_cfg_base = (void *)dev_read_addr_name(dev, "cfg");
	if ((fdt_addr_t)priv->aml_cfg_base == FDT_ADDR_T_NONE) {
		dev_err(dev, "failed to get dbi_base address\n");
		return -EINVAL;
	}

	dev_dbg(dev, "CFG address is 0x%p\n", priv->aml_cfg_base);

	ret = gpio_request_by_name(dev, "reset-gpios", 0,
				   &priv->rst_gpio, GPIOD_IS_OUT);
	if (ret) {
		dev_err(dev, "failed to find reset-gpios property\n");
		return ret;
	}

	ret = reset_get_bulk(dev, &priv->rsts);
	if (ret && ret != -ENODATA && ret != -ENOTSUPP) {
		dev_err(dev, "failed to get resets (ret=%d)\n", ret);
		return ret;
	}

#if CONFIG_IS_ENABLED(CLK)
	ret = clk_get_by_name(dev, "pcie_mac", &priv->mac_clk);
	if (ret && ret != -ENODATA) {
		dev_err(dev, "failed to get pcie_mac clk (ret=%d)\n", ret);
		return ret;
	}

	ret = clk_get_by_name(dev, "pcie_tl", &priv->tl_clk);
	if (ret && ret != -ENODATA) {
		dev_err(dev, "failed to get pcie_tl clk (ret=%d)\n", ret);
		return ret;
	}

	ret = clk_get_by_name(dev, "pp_clk", &priv->pp_clk);
	if (ret && ret != -ENODATA) {
		dev_err(dev, "failed to get pp clk (ret=%d)\n", ret);
		return ret;
	}
#endif

	ret = generic_phy_get_by_name(dev, "pcie-phy", &priv->phy);
	if (ret) {
		dev_err(dev, "failed to get pcie phy (ret=%d)\n", ret);
		return ret;
	}

	ret = dev_read_u32(dev, "num-lanes", &priv->num_lanes);
	if (ret < 0) {
		dev_err(dev, "failed to get num-lanes\n");
		return ret;
	}

	ret = dev_read_u32(dev, "max-link-speed", &priv->max_link_speed);
	if (ret < 0) {
		dev_err(dev, "failed to get max-link-speed\n");
		return ret;
	}

	return 0;
}

/**
 * amlogic_pcie_probe() - Probe the PCIe bus for active link
 *
 * @dev: A pointer to the device being operated on
 *
 * Probe for an active link on the PCIe bus and configure the controller
 * to enable this port.
 *
 * Return: 0 on success, else -ENODEV
 */
static int amlogic_pcie_probe(struct udevice *dev)
{
	struct amlogic_pcie *priv = dev_get_priv(dev);
	struct udevice *ctlr = pci_get_controller(dev);
	struct pci_controller *hose = dev_get_uclass_priv(ctlr);
	int ret = 0;

	priv->dw.first_busno = dev_seq(dev);
	priv->dw.dev = dev;

	ret = amlogic_pcie_parse_dt(dev);
	if (ret)
		return ret;

	if (CONFIG_IS_ENABLED(SECURE_POWER_CONTROL)) {
		if (!dev_read_u32(dev, "pd-id", &priv->pd_id)) {
			pwr_ctrl_psci_smc(priv->pd_id, true);
			dev_info(dev, "enabled power domain %d\n", priv->pd_id);
		}
	}

#if CONFIG_IS_ENABLED(CLK)
	ret = amlogic_pcie_enable_clocks(dev);
	if (ret)
		return ret;
#endif

	amlogic_pcie_disable_ltssm(priv);

	ret = amlogic_pcie_init_port(dev);
	if (ret) {
		dm_gpio_free(dev, &priv->rst_gpio);
		return ret;
	}

	printf("PCIE-%d: Link up (Gen%d-x%d, Bus%d)\n",
	       dev_seq(dev), pcie_dw_get_link_speed(&priv->dw),
	       pcie_dw_get_link_width(&priv->dw),
	       hose->first_busno);

	return pcie_dw_prog_outbound_atu_unroll(&priv->dw,
						PCIE_ATU_REGION_INDEX0,
						PCIE_ATU_TYPE_MEM,
						priv->dw.mem.phys_start,
						priv->dw.mem.bus_start,
						priv->dw.mem.size);
}

static const struct dm_pci_ops amlogic_pcie_ops = {
	.read_config	= pcie_dw_read_config,
	.write_config	= pcie_dw_write_config,
};

static const struct udevice_id amlogic_pcie_ids[] = {
	{ .compatible = "amlogic,dw-pcie" },
	{ }
};

U_BOOT_DRIVER(amlogic_dw_pcie) = {
	.name			= "pcie_dw_amlogic",
	.id			= UCLASS_PCI,
	.of_match		= amlogic_pcie_ids,
	.ops			= &amlogic_pcie_ops,
	.probe			= amlogic_pcie_probe,
	.priv_auto		= sizeof(struct amlogic_pcie),
};
