// SPDX-License-Identifier: GPL-2.0+
/* Hynetek HUSB311 TCPCI sink for early USB PD negotiation. */
#include <dm.h>
#include <cyclic.h>
#include <dm/device_compat.h>
#include <errno.h>
#include <i2c.h>
#include <linux/delay.h>
#include <linux/libfdt.h>
#include <usb/tcpm.h>
#include "tcpm-internal.h"

#define VENDOR_ID		0x00
#define PRODUCT_ID		0x02
#define ALERT			0x10
#define ALERT_CC		BIT(0)
#define ALERT_POWER		BIT(1)
#define ALERT_VBUS_DISCONNECT	BIT(11)
#define ALERT_RX		BIT(2)
#define ALERT_HARD_RESET	BIT(3)
#define ALERT_TX_FAILED		BIT(4)
#define ALERT_TX_DISCARDED	BIT(5)
#define ALERT_TX_SUCCESS	BIT(6)
#define ALERT_FAULT		BIT(9)
#define ALERT_MASK		0x12
#define TCPC_CTRL		0x19
#define ROLE_CTRL		0x1a
#define CC_RD			2
#define CC_OPEN			3
#define ROLE_DRP		BIT(6)
#define POWER_CTRL		0x1c
#define CC_STATUS		0x1d
#define CC_TOGGLING		BIT(5)
#define POWER_STATUS		0x1e
#define VBUS_PRESENT		BIT(2)
#define SOURCING_VBUS		BIT(4)
#define UNINITIALIZED		BIT(6)
#define COMMAND			0x23
#define ENABLE_VBUS_DETECT	0x33
#define RESET_TX_BUFFER		0xdd
#define MSG_HDR_INFO		0x2e
#define HEADER_SOURCE		BIT(0)
#define HEADER_DFP		BIT(3)
#define RX_DETECT		0x2f
#define RX_SOP_AND_RESET	(BIT(0) | BIT(5))
#define RX_BYTE_CNT		0x30
#define RX_FRAME		0x31
#define TRANSMIT		0x50
#define TX_BYTE_CNT		0x51
#define HUSB311_FILTER		0xa1
#define HUSB311_VERSION		0xcf

struct husb311_priv {
	struct cyclic_info poll;
	struct udevice *dev;
	bool in_fixup;
};

static int read16(struct udevice *dev, uint reg, u16 *value)
{
	__le16 raw;
	int ret = dm_i2c_read(dev, reg, (u8 *)&raw, sizeof(raw));

	if (!ret)
		*value = le16_to_cpu(raw);
	return ret;
}

static int write16(struct udevice *dev, uint reg, u16 value)
{
	__le16 raw = cpu_to_le16(value);

	return dm_i2c_write(dev, reg, (u8 *)&raw, sizeof(raw));
}

static int husb311_init(struct udevice *dev)
{
	u16 vid, pid;
	int ret, i;

	ret = read16(dev, VENDOR_ID, &vid);
	if (ret)
		return ret;
	ret = read16(dev, PRODUCT_ID, &pid);
	if (ret)
		return ret;
	if (vid != 0x2e99 || pid != 0x0311)
		return -ENODEV;
	for (i = 0; i < 100; i++) {
		ret = dm_i2c_reg_read(dev, POWER_STATUS);
		if (ret < 0)
			return ret;
		if (!(ret & UNINITIALIZED))
			break;
		mdelay(1);
	}
	if (i == 100)
		return -ETIMEDOUT;
	ret = dm_i2c_reg_read(dev, HUSB311_VERSION);
	if (ret < 0)
		return ret;
	if (!(ret & BIT(7))) {
		ret = dm_i2c_reg_write(dev, 0x9f, 0x80); /* Start HUSB311C. */
		if (ret)
			return ret;
	}
	ret = dm_i2c_reg_write(dev, HUSB311_FILTER, 0x0f);
	if (!ret)
		ret = write16(dev, ALERT_MASK, 0); /* Poll raw alerts until Linux takes over. */
	if (!ret)
		ret = dm_i2c_reg_write(dev, COMMAND, ENABLE_VBUS_DETECT);
	return ret;
}

static int husb311_get_vbus(struct udevice *dev)
{
	int val = dm_i2c_reg_read(dev, POWER_STATUS);

	return val >= 0 && (val & VBUS_PRESENT);
}

static int husb311_set_cc(struct udevice *dev, enum typec_cc_status cc)
{
	/* This boot driver never sources VBUS or disconnects the board's input supply. */
	if (cc != TYPEC_CC_RD)
		return -EOPNOTSUPP;
	return dm_i2c_reg_write(dev, ROLE_CTRL, CC_RD | (CC_RD << 2));
}

static void husb311_decode_cc(u8 val, enum typec_cc_status *cc1, enum typec_cc_status *cc2)
{
	static const enum typec_cc_status rp[] = {
		TYPEC_CC_OPEN, TYPEC_CC_RP_DEF, TYPEC_CC_RP_1_5, TYPEC_CC_RP_3_0,
	};

	*cc1 = rp[val & 3];
	*cc2 = rp[(val >> 2) & 3];
}

static int husb311_get_cc(struct udevice *dev, enum typec_cc_status *cc1,
			  enum typec_cc_status *cc2)
{
	int val = dm_i2c_reg_read(dev, CC_STATUS);

	if (val < 0)
		return val;
	husb311_decode_cc(val, cc1, cc2);
	return 0;
}

static int husb311_get_boot_sink(struct udevice *dev, enum typec_cc_status *cc1,
				 enum typec_cc_status *cc2, enum typec_data_role *data)
{
	u8 config[POWER_STATUS - TCPC_CTRL + 1], pd[2];
	u8 role, cc, power, shift, unused_role;
	u16 alert;
	int ret;

	ret = dm_i2c_read(dev, TCPC_CTRL, config, sizeof(config));
	if (ret)
		return ret;
	ret = dm_i2c_read(dev, MSG_HDR_INFO, pd, sizeof(pd));
	if (ret)
		return ret;
	ret = read16(dev, ALERT, &alert);
	if (ret)
		return ret;

	role = config[ROLE_CTRL - TCPC_CTRL];
	cc = config[CC_STATUS - TCPC_CTRL];
	power = config[POWER_STATUS - TCPC_CTRL];
	shift = (config[0] & BIT(0)) ? 2 : 0;
	unused_role = (role >> (2 - shift)) & 3;
	if (!(power & VBUS_PRESENT) || (power & (UNINITIALIZED | SOURCING_VBUS)) ||
	    (role & ROLE_DRP) || ((role >> shift) & 3) != CC_RD ||
	    (unused_role != CC_RD && unused_role != CC_OPEN) ||
	    (cc & CC_TOGGLING) || !((cc >> shift) & 3) || ((cc >> (2 - shift)) & 3) ||
	    (pd[0] & HEADER_SOURCE) || !(pd[1] & BIT(0)) ||
	    (alert & (ALERT_HARD_RESET | ALERT_VBUS_DISCONNECT | ALERT_FAULT)))
		return write16(dev, ALERT, 0xffff);

	/* Keep pending RX (the controller may already have sent GoodCRC). */
	ret = write16(dev, ALERT, ALERT_TX_SUCCESS | ALERT_TX_FAILED | ALERT_TX_DISCARDED);
	if (ret)
		return ret;
	husb311_decode_cc(cc, cc1, cc2);
	*data = pd[0] & HEADER_DFP ? TYPEC_HOST : TYPEC_DEVICE;
	return 1;
}

static int husb311_polarity(struct udevice *dev, enum typec_cc_polarity polarity)
{
	/* Select the BMC receiver without changing either Rd during initialization. */
	return dm_i2c_reg_clrset(dev, TCPC_CTRL, BIT(0), polarity == TYPEC_POLARITY_CC2);
}

static int husb311_set_vconn(struct udevice *dev, bool enable)
{
	if (enable)
		return -EOPNOTSUPP;
	return dm_i2c_reg_clrset(dev, POWER_CTRL, BIT(0), 0);
}

static int husb311_set_vbus(struct udevice *dev, bool source, bool sink)
{
	return source ? -EOPNOTSUPP : 0;
}

static int husb311_set_pd_rx(struct udevice *dev, bool enable)
{
	return dm_i2c_reg_write(dev, RX_DETECT, enable ? RX_SOP_AND_RESET : 0);
}

static int husb311_set_roles(struct udevice *dev, bool attached,
			     enum typec_role power, enum typec_data_role data)
{
	if (attached && power != TYPEC_SINK)
		return -EOPNOTSUPP;
	return dm_i2c_reg_write(dev, MSG_HDR_INFO, (PD_REV20 << 1) |
				(data == TYPEC_HOST ? BIT(3) : 0));
}

static int husb311_transmit(struct udevice *dev, enum tcpm_transmit_type type,
			    const struct pd_message *msg, unsigned int rev)
{
	u8 buf[1 + sizeof(*msg)];
	int ret;

	if (type != TCPC_TX_SOP || !msg)
		return -EOPNOTSUPP;
	buf[0] = sizeof(msg->header) + 4 * pd_header_cnt_le(msg->header);
	memcpy(buf + 1, msg, buf[0]);
	ret = dm_i2c_write(dev, TX_BYTE_CNT, buf, buf[0] + 1);
	if (ret)
		return ret;
	return dm_i2c_reg_write(dev, TRANSMIT, (rev >= PD_REV30 ? 2 : 3) << 4);
}

static void husb311_receive(struct udevice *dev)
{
	struct pd_message msg = {};
	u8 frame[1 + sizeof(msg)];
	int len = dm_i2c_reg_read(dev, RX_BYTE_CNT);
	bool valid = false;

	/* The TCPC may already have sent GoodCRC. Retry I2C errors on the next poll. */
	if (len < 0)
		return;
	if (len >= 3 && len <= sizeof(frame)) {
		if (dm_i2c_read(dev, RX_FRAME, frame, len))
			return;
		if (frame[0] == TCPC_TX_SOP) {
			memcpy(&msg, frame + 1, len - 1);
			valid = len == 3 + 4 * pd_header_cnt_le(msg.header);
		}
	}
	if (!write16(dev, ALERT, ALERT_RX) && valid)
		tcpm_pd_receive(dev, &msg);
}

static void husb311_poll(struct udevice *dev)
{
	struct tcpm_port *port = dev_get_uclass_plat(dev);
	u16 alert, tx;

	if (read16(dev, ALERT, &alert) || !alert)
		return;
	tx = alert & (ALERT_TX_SUCCESS | ALERT_TX_DISCARDED | ALERT_TX_FAILED);
	if (tx) {
		if (write16(dev, ALERT, tx))
			return;
		dm_i2c_reg_write(dev, COMMAND, RESET_TX_BUFFER);
		if (tx & ALERT_TX_FAILED)
			tcpm_pd_transmit_complete(dev, TCPC_TX_FAILED);
		else if (tx & ALERT_TX_DISCARDED)
			tcpm_pd_transmit_complete(dev, TCPC_TX_DISCARDED);
		else
			tcpm_pd_transmit_complete(dev, TCPC_TX_SUCCESS);
		/* The synchronous TX waiter must advance the message ID before dispatching RX. */
		return;
	}
	if (port->tx_pending)
		return;
	if (write16(dev, ALERT, alert & ~ALERT_RX))
		return;
	if (alert & ALERT_HARD_RESET) {
		tcpm_pd_hard_reset(dev);
		return;
	}
	if (alert & ALERT_CC)
		tcpm_cc_change(dev);
	if (alert & ALERT_POWER)
		tcpm_vbus_change(dev);
	if (alert & ALERT_RX)
		husb311_receive(dev);
}

static void husb311_cyclic(struct cyclic_info *cyclic)
{
	struct husb311_priv *priv = container_of(cyclic, struct husb311_priv, poll);

	/* Defer both the alerts and the policy timers if another transfer owns I2C0. */
	if (!priv->in_fixup && dm_i2c_reg_read(priv->dev, POWER_STATUS) >= 0)
		tcpm_service(priv->dev);
}

void husb311_start_polling(struct udevice *dev)
{
	struct husb311_priv *priv = dev_get_priv(dev);
	struct tcpm_port *port = dev_get_uclass_plat(dev);

	if (priv->dev)
		return;
	printf("HUSB311: %s, explicit=%u, supply=%u mV\n", tcpm_get_state(dev),
	       port->explicit_contract, port->supply_voltage);
	priv->dev = dev;
	cyclic_register(&priv->poll, husb311_cyclic, 2000, "husb311-pd");
}

static int husb311_remove(struct udevice *dev)
{
	struct husb311_priv *priv = dev_get_priv(dev);

	if (priv->dev) {
		cyclic_unregister(&priv->poll);
		priv->dev = NULL;
	}
	return 0;
}

static int husb311_connector(struct udevice *dev, ofnode *connector)
{
	*connector = dev_read_subnode(dev, "connector");
	return ofnode_valid(*connector) ? 0 : -ENOENT;
}

/* Publish the live contract in the device tree passed to the OS. */
static int husb311_write_contract(struct udevice *dev, void *fdt)
{
	struct tcpm_port *port = dev_get_uclass_plat(dev);
	const char *prop = "u-boot,pd-sink-contract";
	enum typec_cc_status cc1, cc2;
	fdt32_t handoff[5];
	int node, ret;
	u16 alert;

	node = fdt_node_offset_by_compatible(fdt, -1, "hynetek,husb311");
	if (node < 0)
		return node == -FDT_ERR_NOTFOUND ? 0 : node;
	ret = fdt_delprop(fdt, node, prop);
	if (ret && ret != -FDT_ERR_NOTFOUND)
		return ret;
	if (!port->explicit_contract || !port->pd_capable || port->state != SNK_READY ||
	    !husb311_get_vbus(dev) || husb311_get_cc(dev, &cc1, &cc2) ||
	    (port->polarity == TYPEC_POLARITY_CC2 ? !cc2 || cc1 : !cc1 || cc2))
		return 0;
	if (read16(dev, ALERT, &alert) ||
	    (alert & (ALERT_HARD_RESET | ALERT_POWER | ALERT_VBUS_DISCONNECT)))
		return 0;

	handoff[0] = cpu_to_fdt32(port->polarity);
	handoff[1] = cpu_to_fdt32(port->data_role);
	handoff[2] = cpu_to_fdt32(port->negotiated_rev);
	handoff[3] = cpu_to_fdt32(port->supply_voltage);
	handoff[4] = cpu_to_fdt32(port->current_limit);
	ret = fdt_setprop(fdt, node, prop, handoff, sizeof(handoff));
	if (!ret)
		printf("HUSB311: PD handoff: %u mV, %u mA, CC%u, %s\n",
		       port->supply_voltage, port->current_limit, port->polarity + 1,
		       typec_data_role_name[port->data_role]);
	return ret;
}

int husb311_fixup_contract(struct udevice *dev, void *fdt)
{
	struct husb311_priv *priv = dev_get_priv(dev);
	int ret;

	priv->in_fixup = true;
	tcpm_service(dev);
	ret = husb311_write_contract(dev, fdt);
	priv->in_fixup = false;
	return ret;
}

static const struct dm_tcpm_ops husb311_ops = {
	.preserve_sink_power = true,
	.get_connector_node = husb311_connector,
	.init = husb311_init,
	.get_boot_sink = husb311_get_boot_sink,
	.get_vbus = husb311_get_vbus,
	.get_cc = husb311_get_cc,
	.set_cc = husb311_set_cc,
	.set_polarity = husb311_polarity,
	.set_vbus = husb311_set_vbus,
	.set_vconn = husb311_set_vconn,
	.set_pd_rx = husb311_set_pd_rx,
	.set_roles = husb311_set_roles,
	.pd_transmit = husb311_transmit,
	.poll_event = husb311_poll,
};

static const struct udevice_id husb311_ids[] = {
	{ .compatible = "hynetek,husb311" },
	{}
};

U_BOOT_DRIVER(husb311) = {
	.name = "husb311",
	.id = UCLASS_TCPM,
	.of_match = husb311_ids,
	.priv_auto = sizeof(struct husb311_priv),
	.remove = husb311_remove,
	.ops = &husb311_ops,
};
