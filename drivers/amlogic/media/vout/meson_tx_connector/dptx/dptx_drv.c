// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

//#include <linux/module.h>
#include <init.h>
//#include <linux/platform_device.h>
#include <dm/of.h>
//#include <dm/of_device.h>
//#include <linux/of_platform.h>
//#include <linux/component.h>
#include <linux/compat.h> //#include <linux/vmalloc.h>
#include <dm/of_addr.h>

#include <amlogic/media/vout/meson_tx_connector/dptx_common/dptx_common.h>
#include <amlogic/media/vout/meson_tx_connector/dptx_common/dptx_hw_common.h>
#include <amlogic/media/vout/meson_tx_connector/meson_tx_log.h>
#include <amlogic/media/vout/meson_tx_connector/venc/meson_venc.h>

//#include <drm/amlogic/meson_drm_bind.h>

#include "../meson_tx_internal.h"
#include "dptx_log.h"
#include "dptx_internal.h"
#include "dptx_hw_opcode.h"

#define DEVICE_NAME "dptx"
#define DPTX_DEV_COUNT 4

static struct dptx_common dptx_devices;

struct dptx_common *get_dptx_device(void)
{
	static bool init;

	if (!init) {
		memset(&dptx_devices, 0, sizeof(dptx_devices));

		dptx_devices.hw_comm = malloc(sizeof(struct dptx_hw_common));
		if (dptx_devices.hw_comm)
			memset(dptx_devices.hw_comm, 0, sizeof(struct dptx_hw_common));

		init = true;
	}

	return &dptx_devices;
}

#if 0
static int dptx_bind_drm(struct device *dev, struct device *master,
			   void *data)
{
	int drm_dptx_id, type;
	struct dptx_common *tx_common = dev_get_drvdata(dev);
	struct meson_drm_bound_data *bound_data = data;

	type = tx_common->is_edp ? DRM_MODE_CONNECTOR_eDP : DRM_MODE_CONNECTOR_DisplayPort;

	if (bound_data->connector_component_bind) {
		drm_dptx_id = bound_data->connector_component_bind
			(bound_data->drm, type,
			&tx_common->base.conn_dev);
		DPTX_INFO("%s dp [%d]\n", __func__, drm_dptx_id);
		tx_common->drm_dptx_id = drm_dptx_id;
	} else {
		DPTX_INFO("no bind func from drm.\n");
	}

	return 0;
}

static void dptx_unbind_drm(struct device *dev, struct device *master,
			      void *data)
{
	int type;
	struct dptx_common *tx_common = dev_get_drvdata(dev);
	struct meson_drm_bound_data *bound_data = data;

	type = tx_common->is_edp ? DRM_MODE_CONNECTOR_eDP : DRM_MODE_CONNECTOR_DisplayPort;

	if (bound_data->connector_component_unbind) {
		bound_data->connector_component_unbind(bound_data->drm, type,
			&tx_common->base.conn_dev);
		DPTX_INFO("%s success\n", __func__);
	} else {
		DPTX_INFO("no unbind func.\n");
	}
}

/*drm component bind ops*/
static const struct component_ops dptx_bind_ops = {
	.bind	= dptx_bind_drm,
	.unbind	= dptx_unbind_drm,
};

static int dptx_get_dt_info(struct platform_device *pdev,
	struct dptx_common *tx_comm, struct dptx_hw_common *hw_comm)
{
	int ret;
	u32 dev_index = 0;
	u32 irq_index;
	u32 val = 0;
	u32 i;
	struct resource res;
	struct device_node *np = pdev->dev.of_node;
	struct dptx_cap *tx_cap = kzalloc(sizeof(*tx_cap), GFP_KERNEL);

	if (!tx_comm || !hw_comm)
		return -1;

	if (!pdev->dev.of_node)
		return -1;
	ret = of_property_read_u32(pdev->dev.of_node, "dev_index", &dev_index);
	if (ret) {
		DPTX_INFO("%s: no index exist, default to 0\n", __func__);
		tx_comm->dev_idx = 0;
	} else {
		if (dev_index >= DPTX_DEV_COUNT) {
			DPTX_ERROR("%s: index %d exceed maximum count\n", __func__, dev_index);
			return -1;
		}

		tx_comm->dev_idx = dev_index;
	}
	hw_comm->dev_idx = tx_comm->dev_idx;

	/* get tx capability from dts */
	tx_comm->base.tx_cap = tx_cap;
	ret = of_property_read_u32(pdev->dev.of_node, "max_link_rate", &val);
	if (ret) {
		DPTX_INFO("%s: no max_link_rate, default to 5400000\n", __func__);
		tx_cap->max_link_rate = 54000000;
	} else {
		tx_cap->max_link_rate = val;
	}
	ret = of_property_read_u32(pdev->dev.of_node, "max_lane_count", &val);
	if (ret) {
		DPTX_INFO("%s: no max_lane_count, default to 4\n", __func__);
		tx_cap->max_lane_count = 4;
	} else {
		tx_cap->max_lane_count = val;
	}
	ret = of_property_read_u32(pdev->dev.of_node, "max_fresh_rate", &val);
	if (ret) {
		DPTX_INFO("%s: no max_fresh_rate, default to 60\n", __func__);
		tx_cap->max_fresh_rate = 60;
	} else {
		tx_cap->max_fresh_rate = val;
	}
	ret = of_property_read_u32(pdev->dev.of_node, "max_h_active", &val);
	if (ret) {
		DPTX_INFO("%s: no max_h_active, default to 3840\n", __func__);
		tx_cap->max_h_active = 3840;
	} else {
		tx_cap->max_h_active = val;
	}
	ret = of_property_read_u32(pdev->dev.of_node, "max_h_active", &val);
	if (ret) {
		DPTX_INFO("%s: no max_v_active, default to 2160\n", __func__);
		tx_cap->max_v_active = 2160;
	} else {
		tx_cap->max_v_active = val;
	}
	ret = of_property_read_u32(pdev->dev.of_node, "pxp_mode", &val);
	if (ret)
		tx_comm->base.pxp_mode = 0;
	else
		tx_comm->base.pxp_mode = !!val;
	hw_comm->hw_base.pxp_mode = tx_comm->base.pxp_mode;
	DPTX_INFO("%s: pxp_mode:%d\n", __func__, tx_comm->base.pxp_mode);

	hw_comm->hw_base.regs_region = kzalloc(sizeof(*hw_comm->hw_base.regs_region) * REG_IDX_MAX,
		GFP_KERNEL);
	if (!hw_comm->hw_base.regs_region) {
		DPTX_ERROR("cannot alloc memory for regs_region\n");
		return -ENOMEM;
	}
	/* get the core, vpu, ana, ... etc address from dts */
	for (i = 0; i < REG_IDX_MAX; i++) {
		if (of_address_to_resource(np, i, &res)) {
			DPTX_ERROR("not get regbase index %d\n", i);
			return PTR_ERR(&res);
		}
		hw_comm->hw_base.regs_region[i].phy_addr = res.start;
		hw_comm->hw_base.regs_region[i].size = resource_size(&res);
		hw_comm->hw_base.regs_region[i].p = devm_ioremap(&pdev->dev, res.start,
					     resource_size(&res));
		if (IS_ERR(hw_comm->hw_base.regs_region[i].p))
			return -ENOMEM;

		DPTX_DEBUG("Mapped Addr: 0x%x\n", res.start);
	}

	if (tx_comm->is_edp == 0) {
		irq_index = platform_get_irq_byname(pdev, "apb_dp_int");
		if (irq_index == -ENXIO) {
			DPTX_ERROR("%s: apb_dp_int not found\n", __func__);
			return -ENXIO;
		}
		hw_comm->dptx_irq_id = irq_index;
		irq_index = platform_get_irq_byname(pdev, "hdcp2tx_intr");
		if (irq_index == -ENXIO) {
			DPTX_ERROR("%s: hdcp2tx_intr not found\n", __func__);
			return -ENXIO;
		}
		hw_comm->hdcp2tx_irq_id = irq_index;
	} else {
		irq_index = platform_get_irq_byname(pdev, "apb_int_edptx");
		if (irq_index == -ENXIO) {
			DPTX_ERROR("%s: apb_int_edptx not found\n", __func__);
			return -ENXIO;
		}
		hw_comm->dptx_irq_id = irq_index;
	}

	return 0;
}
#endif

static int dptx_get_dt_info(struct dptx_common *tx_comm,
			struct dptx_hw_common *hw_comm)
{
	int ret;
	u32 dev_index = 0;
	//u32 irq_index;
	//u32 val = 0;
	//u32 i;
	//struct resource res;
	struct dptx_cap *tx_cap = kzalloc(sizeof(*tx_cap), GFP_KERNEL);
	const void *dt_blob;
	int node;
	char *propdata;
	//todo for build pass
	//struct platform_device *pdev;
	//struct device_node *np;

	if (!tx_comm || !hw_comm) {
		kfree(tx_cap);
		return -1;
	}

	dt_blob = gd->fdt_blob;
	if (dt_blob == NULL) {
		kfree(tx_cap);
		DPTX_INFO("ERR: dptx: dt_blob is null\n");
		return -1;
	}

	ret = fdt_check_header(dt_blob);
	if (ret < 0) {
		kfree(tx_cap);
		DPTX_INFO("ERR: dptx: check dts: %s\n", fdt_strerror(ret));
		return -1;
	}

	node = fdt_path_offset(dt_blob, "/dptx");
	if (node < 0) {
		kfree(tx_cap);
		DPTX_INFO("ERR: dptx: not find /dptxtx node: %s\n", fdt_strerror(node));
		return -1;
	}

	propdata = (char *)fdt_getprop(dt_blob, node, "dev_index", NULL);
	if (propdata) {
		dev_index = be32_to_cpup((u32 *)propdata);
		if (dev_index <= 0 || dev_index >= DPTX_DEV_COUNT) {
			tx_comm->dev_idx = 0;
			DPTX_INFO("%s: index exceed maximum count and set 0\n", __func__);
		} else {
			tx_comm->dev_idx = dev_index;
		}
	} else {
		tx_comm->dev_idx = 0;
		DPTX_INFO("%s: no index exist, default to 0\n", __func__);
	}
	hw_comm->dev_idx = tx_comm->dev_idx;

	/* get tx capability from dts */
	tx_comm->base.tx_cap = tx_cap;
	propdata = (char *)fdt_getprop(dt_blob, node, "max_link_rate", NULL);
	if (propdata) {
		tx_cap->max_link_rate = be32_to_cpup((u32 *)propdata);
	} else {
		DPTX_INFO("%s: no max_link_rate, default to 5400000\n", __func__);
		tx_cap->max_link_rate = 54000000;
	}
	propdata = (char *)fdt_getprop(dt_blob, node, "max_lane_count", NULL);
	if (propdata) {
		tx_cap->max_lane_count = be32_to_cpup((u32 *)propdata);
	} else {
		DPTX_INFO("%s: no max_lane_count, default to 4\n", __func__);
		tx_cap->max_lane_count = 4;
	}
	propdata = (char *)fdt_getprop(dt_blob, node, "max_fresh_rate", NULL);
	if (propdata) {
		tx_cap->max_fresh_rate = be32_to_cpup((u32 *)propdata);
	} else {
		DPTX_INFO("%s: no max_fresh_rate, default to 60\n", __func__);
		tx_cap->max_fresh_rate = 60;
	}
	propdata = (char *)fdt_getprop(dt_blob, node, "max_h_active", NULL);
	if (propdata) {
		tx_cap->max_h_active = be32_to_cpup((u32 *)propdata);
	} else {
		DPTX_INFO("%s: no max_h_active, default to 3840\n", __func__);
		tx_cap->max_h_active = 3840;
	}
	propdata = (char *)fdt_getprop(dt_blob, node, "max_v_active", NULL);
	if (propdata) {
		tx_cap->max_v_active = be32_to_cpup((u32 *)propdata);
	} else {
		DPTX_INFO("%s: no max_v_active, default to 3840\n", __func__);
		tx_cap->max_v_active = 3840;
	}
	propdata = (char *)fdt_getprop(dt_blob, node, "pxp_mode", NULL);
	if (propdata)
		tx_comm->base.pxp_mode = be32_to_cpup((u32 *)propdata);
	else
		tx_comm->base.pxp_mode = 0;
	hw_comm->hw_base.pxp_mode = tx_comm->base.pxp_mode;
	DPTX_INFO("%s: pxp_mode:%d\n", __func__, tx_comm->base.pxp_mode);

#if 0
	hw_comm->hw_base.regs_region = kzalloc(sizeof(*hw_comm->hw_base.regs_region) * REG_IDX_MAX,
		GFP_KERNEL);
	if (!hw_comm->hw_base.regs_region) {
		DPTX_ERROR("cannot alloc memory for regs_region\n");
		return -ENOMEM;
	}
	//todo maybe get addr fauk
	/* get the core, vpu, ana, ... etc address from dts */
	for (i = 0; i < REG_IDX_MAX; i++) {
		if (of_address_to_resource(np, i, &res)) {
			DPTX_ERROR("not get regbase index %d\n", i);
			return PTR_ERR(&res);
		}
		hw_comm->hw_base.regs_region[i].phy_addr = res.start;
		hw_comm->hw_base.regs_region[i].size = resource_size(&res);
		hw_comm->hw_base.regs_region[i].p = devm_ioremap(&pdev->dev, res.start,
					     resource_size(&res));
		if (IS_ERR(hw_comm->hw_base.regs_region[i].p))
			return -ENOMEM;

		DPTX_INFO("Mapped Addr: 0x%x\n", res.start);
	}

	if (tx_comm->is_edp == 0) {
		irq_index = platform_get_irq_byname(pdev, "apb_dp_int");
		if (irq_index == -ENXIO) {
			DPTX_ERROR("%s: apb_dp_int not found\n", __func__);
			return -ENXIO;
		}
		hw_comm->dptx_irq_id = irq_index;
		irq_index = platform_get_irq_byname(pdev, "hdcp2tx_intr");
		if (irq_index == -ENXIO) {
			DPTX_ERROR("%s: hdcp2tx_intr not found\n", __func__);
			return -ENXIO;
		}
		hw_comm->hdcp2tx_irq_id = irq_index;
	} else {
		irq_index = platform_get_irq_byname(pdev, "apb_int_edptx");
		if (irq_index == -ENXIO) {
			DPTX_ERROR("%s: apb_int_edptx not found\n", __func__);
			return -ENXIO;
		}
		hw_comm->dptx_irq_id = irq_index;
	}
#endif
	kfree(tx_cap);

	return 0;
}

static struct meson_tx_phy *meson_tx_probe_phy(struct meson_tx_hw *tx_hw)
{
	struct meson_tx_phy *tx_phy = NULL;

#if 0
	struct platform_device *phy_pdev;
	struct device_node *phy_node;

	phy_node = of_parse_phandle(dev->of_node, "tx_phy", 0);
	if (!phy_node) {
		dev_err(dev, "cannot find phy device\n");
		return NULL;
	}

	phy_pdev = of_find_device_by_node(phy_node);
	if (phy_pdev)
		tx_phy = platform_get_drvdata(phy_pdev);

	of_node_put(phy_node);

	if (!phy_pdev) {
		dev_err(dev, "%s: phy driver is not ready\n", __func__);
		return NULL;
	}
	if (!tx_phy) {
		put_device(&phy_pdev->dev);
		dev_err(dev, "%s: phy driver is not ready\n", __func__);
		return NULL;
	}
#endif
	return tx_phy;
}

static struct meson_tx_clk *meson_tx_probe_clk(struct device *dev)
{
	//struct platform_device *clk_pdev;
	//struct device_node *clk_node;
	struct meson_tx_clk *tx_clk = NULL;

#if 0
	clk_node = of_parse_phandle(dev->of_node, "tx_clk", 0);
	if (!clk_node) {
		dev_err(dev, "cannot find tx_clk node\n");
		return NULL;
	}

	clk_pdev = of_find_device_by_node(clk_node);
	if (clk_pdev)
		tx_clk = platform_get_drvdata(clk_pdev);
	of_node_put(clk_node);

	if (!clk_pdev) {
		dev_err(dev, "%s: tx_clk driver is not ready\n", __func__);
		return NULL;
	}
	if (!tx_clk) {
		put_device(&clk_pdev->dev);
		dev_err(dev, "%s: tx_clk driver is not ready\n", __func__);
		return NULL;
	}
#endif
	return tx_clk;
}

static int dptx_probe(struct dptx_common *tx_comm)
{
#if 0
	int ret = 0;
	struct dptx_common *tx_comm;
	struct meson_tx_hw *tx_hw;
	const struct meson_tx_plat_data *plat_data;
	struct device *device = &pdev->dev;

	struct meson_tx_phy *tx_phy;
	struct meson_tx_clk *tx_clk;

	tx_comm = kzalloc(sizeof(*tx_comm), GFP_KERNEL);

	if (!tx_comm)
		return -ENOMEM;

	/* get config from device tree match */
	plat_data = of_device_get_match_data(&pdev->dev);

	tx_hw = plat_data->alloc_tx_hw();
	tx_comm->is_edp	= plat_data->is_edp;
	tx_comm->base.pdev = device;

	/* dptx common init */
	ret = dptx_common_init(tx_comm, tx_hw);
	if (ret < 0)
		return -ENOMEM;

	/* get config from dts */
	dptx_get_dt_info(pdev, tx_comm, tx_comm->hw_comm);

	/* dptx probe phy */
	tx_phy = meson_tx_probe_phy(device, tx_hw);

	/* dptx tx hw setup tx_phy */
	meson_tx_hw_setup_phy(tx_hw, tx_phy);
	tx_hw->init_tx_hw(tx_hw);

	tx_clk = meson_tx_probe_clk(device);
	meson_tx_hw_setup_clk(tx_hw, tx_clk);

	dev_set_drvdata(device, tx_comm);

	component_add(device, &dptx_bind_ops);

	DPTX_INFO("%s for dev_index[%d]\n", __func__, tx_comm->dev_idx);

	return 0;
#endif
	int ret = 0;
	//struct dptx_common *tx_comm;
	struct meson_tx_hw *tx_hw;

	struct meson_tx_phy *tx_phy;
	struct meson_tx_clk *tx_clk;

	if (!tx_comm)
		return -ENOMEM;

	tx_hw = dptx20_alloc_tx_hw();

	/* dptx common init */
	ret = dptx_common_init(tx_comm, tx_hw);
	if (ret < 0)
		return -ENOMEM;

	/* get config from dts */
	dptx_get_dt_info(tx_comm, tx_comm->hw_comm);

	/* dptx probe phy */
	tx_phy = meson_tx_probe_phy(tx_hw);

	/* dptx tx hw setup tx_phy */
	meson_tx_hw_setup_phy(tx_hw, tx_phy);
	tx_hw->init_tx_hw(tx_hw); //need

	tx_clk = meson_tx_probe_clk(tx_comm->base.dev);
	meson_tx_hw_setup_clk(tx_hw, tx_clk);

//	dev_set_drvdata(device, tx_comm);

//	component_add(device, &dptx_bind_ops);

	DPTX_INFO("%s for dev_index[%d]\n", __func__, tx_comm->dev_idx);

	return 0;
}

#if 0
static void dptx_remove(struct platform_device *pdev)
{
	const struct meson_tx_plat_data *plat_data;
	struct device *device = &pdev->dev;
	struct dptx_common *tx_comm = dev_get_drvdata(device);
	/* get config from device tree match */
	plat_data = of_device_get_match_data(&pdev->dev);

	if (!tx_comm)
		return;

	component_del(device, &dptx_bind_ops);
	dev_set_drvdata(device, NULL);

	dptx_common_uninit(tx_comm);
	tx_comm->base.tx_hw_base->uninit_tx_hw(tx_comm->base.tx_hw_base);
	plat_data->free_tx_hw(tx_comm->base.tx_hw_base);

	DPTX_INFO("%s for dev_index[%d]\n", __func__, tx_comm->dev_idx);
	kfree(tx_comm);
	tx_comm = NULL;
}

static struct meson_tx_plat_data dptx_plat_data_a9 = {
	.alloc_tx_hw	= dptx20_alloc_tx_hw,
	.free_tx_hw		= dptx20_free_tx_hw,
	.is_edp			= 0,
};

static struct meson_tx_plat_data edp_plat_data_a9 = {
	.alloc_tx_hw	= dptx20_alloc_tx_hw,
	.free_tx_hw		= dptx20_free_tx_hw,
	.is_edp			= 1,
};

static const struct of_device_id dptx_of_match[] = {
	{
		.compatible	= "amlogic, dptx-t7c",
		.data		= &dptx_plat_data_a9,
	},
	{
		.compatible	= "amlogic, dptx-a9",
		.data		= &dptx_plat_data_a9,
	},
	{
		.compatible	= "amlogic, edp-a9",
		.data		= &edp_plat_data_a9,
	},
	{},
};

static struct platform_driver dptx_driver = {
	.probe	 = dptx_probe,
	.remove	 = dptx_remove,
	.driver	 = {
		.name = DEVICE_NAME,
		.owner	= THIS_MODULE,
		.of_match_table = of_match_ptr(dptx_of_match),
	}
};

int  __init dptx_init(void)
{
	return platform_driver_register(&dptx_driver);
}

void __exit dptx_exit(void)
{
	DPTX_INFO("%s\n", __func__);
	platform_driver_unregister(&dptx_driver);
}
#endif

//todo get device from dts and judgement dp/edp
void dptx_init(void)
{
	struct dptx_common *dptx_comm = get_dptx_device();

	dptx_comm->hw_comm->dev_idx = 0x123;
	/* TODO：enc_index and enc_type need to be declared in the dts file.*/
	dptx_comm->hw_comm->enc_index = 0;
	dptx_comm->hw_comm->enc_type = VENC_ENCP;
	DPTX_INFO("dev_idx = 0x%x\n", dptx_comm->hw_comm->dev_idx);
	dptx_probe(dptx_comm);
	meson_venc_init();
}
