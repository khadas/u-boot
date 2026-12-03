// SPDX-License-Identifier: GPL-2.0+
/*
 * (C) Copyright 2017 - Beniamino Galvani <b.galvani@gmail.com>
 */
#include <asm/arch-meson/i2c.h>
#include <asm/io.h>
#include <clk.h>
#include <dm.h>
#include <i2c.h>
#include <dm/device_compat.h>
#include <dm/pinctrl.h>
#include <linux/delay.h>

#define I2C_TIMEOUT_MS		500

/* CFG RDY fields */
#define RDY_TEE_ONLY		BIT(1)
#define RDY_IF			BIT(0)

/* CFG I2C fields */
#define I2C_RX_THR		GENMASK(23, 16)
#define I2C_TX_THR		GENMASK(15, 8)
#define I2C_DMA			BIT(4)
#define I2C_HW_NEG		BIT(3)
#define I2C_HW_POS		BIT(2)
#define I2C_JOIN_RX		BIT(1)
#define I2C_JOIN_TX		BIT(0)

/* CFG BUS fields */
#define BUS_NO_STOP		BIT(18)//after soc c5 support this bit. others invalid.
#define BUS_SPEED_MODE		BIT(17)
#define BUS_SLAVE_MODE		BIT(16)
#define BUS_FILTLE_MASK		GENMASK(15, 12)
#define BUS_RATIO_MASK		GENMASK(11, 0)

/* CFG START fields */
#define START_STRAT		BIT(31)
#define START_LEN		GENMASK(23, 12)
#define START_LEN_SHIFT		12
#define START_10_BITS		BIT(11) /*only 7bit now*/
#define START_SLAVE_ADDR	GENMASK(10, 1)
#define START_READ		BIT(0)

/* CFG TX_RX fields */
#define TX_RX_EMPTY		BIT(9)
#define TX_RX_FULL		BIT(8)
#define TX_RX_DATA		GENMASK(7, 0)

/*CGF IRQ fields */
#define RCH_ERROR		BIT(0)
#define WCH_ERROR		BIT(1)
#define NCK_ERROR		BIT(2)
#define RX_EMPTY		BIT(3)
#define TX_FULL			BIT(4)
#define RX_FIFO_READ		BIT(5)
#define TX_FIFO_WRITE		BIT(6)
#define PHY_DONE		BIT(7)
/*
 * when phy error occur, no transfer done irq.
 */
#define TRANS_DONE		(PHY_DONE | NCK_ERROR)
#define TRANS_ERROR		(RCH_ERROR | WCH_ERROR | NCK_ERROR)

/*A9 and new IRQ fields*/
#define A9_NCK_ERROR		BIT(0)
#define A9_RX_EMPTY		BIT(1)
#define A9_RX_FULL		BIT(2)
#define A9_TX_EMPTY		BIT(3)
#define A9_TX_FULL		BIT(4)
#define A9_RX_FIFO_READ		BIT(5)
#define A9_TX_FIFO_WRITE	BIT(6)
#define A9_PHY_DONE		BIT(7)
#define A9_TASK_DONE		BIT(8)
#define A9_ALL_DONE		BIT(9)

#define A9_TRANS_DONE		(A9_PHY_DONE | A9_NCK_ERROR)
#define A9_TRANS_ERROR		(A9_NCK_ERROR)

/* SHAKE_BLK_CNT fields */
#define BLK_CNT_MASK		GENMASK(16, 4)
#define BLK_CNT_SHIFTS		4

// #define I2C_PXP
// #define M_DEBUG
struct i2c_regs {
	u32 cfg_rdy;
	u32 cfg_i2c;
	u32 cfg_start;
	u32 cfg_bus;
	u32 tx_rd_addr;
	u32 tx_wr_addr;
	u32 rx_rd_addr;
	u32 rx_wr_addr;
	u32 cfg_tx;
	u32 cfg_rx;
	u32 reserved1;
	u32 reserved2;
	u32 cfg_irq_state;
	u32 cfg_irq_en;
	u32 cfg_shake;
};

struct meson_i2c_data {
	u32 clkin_rate;
	u32 xfer_done_bits;
	u32 xfer_err_bits;
};

struct meson_i2c {
	struct clk clk;
	u32 clk_rate;
	struct i2c_regs *regs;
	struct i2c_msg *msg;	/* Current I2C message */
	bool last;		/* Whether the message is the last */
	bool busy;
	uint count;		/* Number of bytes in the current transfer */
	uint pos;		/* Position of current transfer in message */
	uint fifo_depth;
	struct meson_i2c_data *data;
	uint speed;
	struct udevice *dev;
	u32 quirks;
};

#define I2C_QUIRK_NEED_NOSTOP	BIT(0)

#ifdef M_DEBUG
static void meson_i2c_dump_reg(struct meson_i2c *i2c, const char func[23], int line)
{
	u32 data;
	int i;

	for (i =0 ; i < 8; i++) {
		data = readl((unsigned char *)i2c->regs + i * 4);
		printf("meson i2c: i2c reg0x%p : 0x%x\n, line:%d",
			(unsigned char *)i2c->regs + i * 4, data, line);
	} //avoid read RX/TX reg, beacasue this operation will change data in these regs.
	for (i = 0 ; i < 3; i++) {
		data = readl((unsigned char *)i2c->regs + 0x30 + i * 4);
		printf("meson i2c: i2c reg0x%p : 0x%x\n, line:%d",
			(unsigned char *)i2c->regs + i * 4, data, line);
	}

}
#endif

static inline bool meson_i2c_has_quirk(struct meson_i2c *i2c, u32 quirk)
{
	return (i2c->quirks & quirk);
}

static bool meson_i2c_qurik_generate_nostop(struct meson_i2c *i2c)
{
	return (meson_i2c_has_quirk(i2c, I2C_QUIRK_NEED_NOSTOP) &&
				!i2c->last &&
				i2c->msg->len);
}

static int controller_is_error(struct meson_i2c *i2c)
{
	int ret = 0;

	if (readl(&i2c->regs->cfg_irq_state) & i2c->data->xfer_err_bits)
		ret = -ENXIO;

	return ret;
}

static int controller_is_done(struct meson_i2c *i2c)
{
	return readl(&i2c->regs->cfg_irq_state) & i2c->data->xfer_done_bits;
}

static void clear_irq_status(struct meson_i2c *i2c, u32 irq_bits)
{
	writel(irq_bits, &i2c->regs->cfg_irq_state);
}

static int wait_controller_done(struct meson_i2c *i2c)
{
	ulong time_cnt = 0;
	int ret = 0;

	time_cnt = get_timer(0);
	while (!controller_is_done(i2c)) {
		if (get_timer(time_cnt) > I2C_TIMEOUT_MS)
			return -ETIMEDOUT;
	}
	ret = controller_is_error(i2c);

	return ret;
}

static int get_tx_count(struct meson_i2c *i2c)
{
	int rd_val;

	rd_val = (readl(&i2c->regs->cfg_shake) & BLK_CNT_MASK) >> BLK_CNT_SHIFTS;

	return rd_val;
}

static int wait_tx_done(struct meson_i2c *i2c, u32 des_count)
{
	ulong time_cnt = 0;
	int ret = 0;

	time_cnt = get_timer(0);
	while (get_tx_count(i2c) != des_count) {
		if (get_timer(time_cnt) > I2C_TIMEOUT_MS)
			return -ETIMEDOUT;
		ret = controller_is_error(i2c);
		if (ret)
			return ret;
	}

	return ret;
}

/*
 * Retrieve data for the current transfer (which can be at most 8
 * bytes) from the device internal buffer.
 */
static void meson_i2c_push_data_to_user(struct meson_i2c *i2c, u8 data)
{
	u8 *buf = i2c->msg->buf + i2c->pos;

	i2c->count = 1;
	*buf = data;
	debug("meson i2c: read data %08x\n", *buf);
}

/*
 * Write data for the current transfer (which can be at most 8 bytes)
 * to the device internal buffer.
 */
static void meson_i2c_put_data(struct meson_i2c *i2c, u8 *buf, int len)
{
	int i;

	if (!buf) {//this i2c module when trans 0 byte, must put at least 1.
		writel(0x00,  &i2c->regs->cfg_tx);
		return;
	}
	for (i = 0; i < len; i++, buf++) {
		writel(*buf, &i2c->regs->cfg_tx);
		debug("meson i2c: write data %08x sequence %d\n", *buf, i);
	}
}

/*
 * Prepare the next transfer: pick the next 8 bytes in the remaining
 * part of message and write tokens and data (if needed) to the
 * device.
 */
static void meson_i2c_prepare_xfer(struct meson_i2c *i2c)
{
	bool write = !(i2c->msg->flags & I2C_M_RD);

	if (write) {
		i2c->count = min(i2c->msg->len - i2c->pos, i2c->fifo_depth);
		meson_i2c_put_data(i2c, i2c->msg->buf + i2c->pos, i2c->count);
	}
}

static void meson_i2c_do_start(struct meson_i2c *i2c, struct i2c_msg *msg)
{
	unsigned int reg_val, len = msg->len;

	//if TX and not last xfer, need add no stop
	if (meson_i2c_qurik_generate_nostop(i2c))
		len = msg->len + 1;
	reg_val = (unsigned int)((msg->addr << 1) |
				((msg->flags & I2C_M_RD) ? START_READ : 0) |
				((len & 0xfff) << 12));
	clrsetbits_le32(&i2c->regs->cfg_start, START_SLAVE_ADDR | START_READ | START_LEN,
					reg_val);
#ifdef M_DEBUG
	meson_i2c_dump_reg(i2c, __func__, __LINE__);
#endif

}

static void meson_i2c_reset_fifo(struct meson_i2c *i2c)
{
	writel(0x00, &i2c->regs->tx_rd_addr);
	writel(0x00, &i2c->regs->tx_wr_addr);
	writel(0x00, &i2c->regs->rx_rd_addr);
	writel(0x00, &i2c->regs->rx_wr_addr);
}

static void meson_i2c_add_stop(struct meson_i2c *i2c)
{
	clrbits_le32(&i2c->regs->cfg_bus, BUS_NO_STOP);
}

static int meson_i2c_no_stop(struct meson_i2c *i2c)
{
	int ret = 0;
	int trans_cnt;
	u32 time_cnt = 0;

	//check data trans done
	while (true) {
		trans_cnt = (readl(&i2c->regs->cfg_shake) & BLK_CNT_MASK) >> BLK_CNT_SHIFTS;
		if (trans_cnt >= i2c->msg->len)
			break;
		/*time out*/
		if (time_cnt > I2C_TIMEOUT_MS * 1000) {
			ret =  -ETIMEDOUT;
			goto no_stop_out;
		}
		udelay(1);
		time_cnt++;
	}
	udelay(20);//must delay controller idle
	pinctrl_select_state(i2c->dev, "sleep");//release SDA/SCL line
	writel(i2c->msg->len << START_LEN_SHIFT, &i2c->regs->cfg_start);//stop controller
	writel(0xaf, &i2c->regs->cfg_tx);//write visual xfer
	//wait trans done
	ret = wait_controller_done(i2c);

no_stop_out:
	meson_i2c_reset_fifo(i2c);
	pinctrl_select_state(i2c->dev, "default");

	return ret;
}

static int meson_i2c_xfer_msg(struct meson_i2c *i2c, struct i2c_msg *msg,
			      int last)
{
	ulong start;
	s32 ret;
	u32 rd_val;

	debug("meson i2c: %s addr 0x%x len %u\n",
	      (msg->flags & I2C_M_RD) ? "read" : "write",
	      msg->addr, msg->len);

	i2c->msg = msg;
	i2c->last = last;
	i2c->pos = 0;
	i2c->count = 0;
	if (last)
		meson_i2c_add_stop(i2c);
	//fill trans len, slave addr and R/W cmd for this msg
	meson_i2c_do_start(i2c, msg);
	/* start the transfer */
	setbits_le32(&i2c->regs->cfg_start, START_STRAT);
	do {
		if (msg->flags & I2C_M_RD) {//for rx
			start = get_timer(0);
			do {
				rd_val = readl(&i2c->regs->cfg_rx);
				if (get_timer(start) > I2C_TIMEOUT_MS) {
					printf("meson i2c: rx timeout\n");
					ret = -ETIMEDOUT;
					goto xfer_out;
				}
				ret = controller_is_error(i2c);
				if (ret)
					goto xfer_out;
			} while(rd_val & TX_RX_EMPTY);//waiting data
			meson_i2c_push_data_to_user(i2c, rd_val & TX_RX_DATA);
		} else { //for tx
			meson_i2c_prepare_xfer(i2c);
			ret = wait_tx_done(i2c, i2c->pos + i2c->count);
			if (ret)
				goto xfer_out;
		}
		i2c->pos += i2c->count;
	} while (i2c->pos < msg->len);
	//if TX and not last xfer, need add no stop
	if (meson_i2c_qurik_generate_nostop(i2c)) {
		ret = meson_i2c_no_stop(i2c);
		if (ret)
			goto xfer_out;
	} else {
		//wait trans done
		ret = wait_controller_done(i2c);
	}
xfer_out:
	clear_irq_status(i2c, 0xffff);//clear all irq
	meson_i2c_reset_fifo(i2c);

	return ret;
}

static int meson_i2c_set_speed(struct meson_i2c *i2c)
{
	unsigned long clk_rate = i2c->clk_rate;
	unsigned int div;

	div = DIV_ROUND_UP(clk_rate, i2c->speed);

	/* clock divider has 12 bits */
	if (div >= (1 << 12)) {
		printf("meson i2c: requested bus frequency too low\n");
		div = (1 << 12) - 1;
	} else if (div <= 8) {
		//if b_ratio<=8, chip will set SCL = clk/8
		printf("meson i2c: requested bus frequency too high\n");
	}
#ifdef I2C_PXP
	div = 0x40;
#endif
	/*
	if (i2c->speed > 100000)
		clrbits_le32(&i2c->regs->cfg_bus, BUS_SPEED_MODE);
	else
	*/
	clrsetbits_le32(&i2c->regs->cfg_bus, BUS_SPEED_MODE, BUS_SPEED_MODE);
	/*CFG_BUS reg:11 - 0 bits*/
	clrsetbits_le32(&i2c->regs->cfg_bus, BUS_RATIO_MASK, div);
	debug(" meson i2c %s: clk %lu, freq %u, div %u\n",
		__func__, clk_rate, i2c->speed, div);

	return 0;
}

static int meson_i2c_set_bus_speed(struct udevice *bus, unsigned int speed)
{
	struct meson_i2c *i2c = dev_get_priv(bus);

	i2c->speed = speed;
	meson_i2c_set_speed(i2c);

	return 0;
}

static void meson_i2c_init(struct meson_i2c *i2c)
{
	clrbits_le32(&i2c->regs->cfg_start, START_STRAT);
	clrsetbits_le32(&i2c->regs->cfg_bus, BUS_FILTLE_MASK | BUS_NO_STOP, 1 << 12 | BUS_NO_STOP);
	clear_irq_status(i2c, 0xffff);
	/*
	 * no need irq in polling mode.
	 */
	writel(0, &i2c->regs->cfg_irq_en);
	//set fifo depth and should clear dma mode avoid tcon set DMA before
	clrsetbits_le32(&i2c->regs->cfg_i2c, I2C_DMA | I2C_RX_THR | I2C_TX_THR, 16 << 16 | 16 << 8);
	i2c->fifo_depth = 16;
	meson_i2c_reset_fifo(i2c);
	meson_i2c_set_speed(i2c);
}

static void meson_i2c_cleanup(struct meson_i2c *i2c)
{
	clrbits_le32(&i2c->regs->cfg_start, START_STRAT);
	writel(0x0, &i2c->regs->cfg_irq_en);
	writel(0xffff, &i2c->regs->cfg_irq_state);
	meson_i2c_reset_fifo(i2c);
}

static int meson_i2c_xfer(struct udevice *bus, struct i2c_msg *msg,
			  int nmsgs)
{
	struct meson_i2c *i2c = dev_get_priv(bus);
	int i, ret = 0;

	/* A cyclic PD poll may run from udelay() inside another I2C transfer. */
	if (i2c->busy)
		return -EBUSY;
	i2c->busy = true;
	meson_i2c_init(i2c);//must init i2c in every xfer
	for (i = 0; i < nmsgs; i++) {
		ret = meson_i2c_xfer_msg(i2c, msg + i, i == nmsgs - 1);
		if (ret)
			break;
	}

	meson_i2c_cleanup(i2c);
	i2c->busy = false;

	return ret;
}

static int meson_i2c_probe(struct udevice *bus)
{
	struct meson_i2c *i2c = dev_get_priv(bus);
	int ret;

	i2c->data = (struct meson_i2c_data *)dev_get_driver_data(bus);
	ret = clk_get_by_name(bus, "gate", &i2c->clk);
	if (ret) {
		debug("clock 'gate' not found, use default clock rate\n");
		i2c->clk_rate = i2c->data->clkin_rate;
	} else {
		i2c->clk_rate = clk_get_rate(&i2c->clk);
	}

	if (i2c->clk_rate == 0) {
		dev_err(bus, "failed to get clk rate\n");
		return -EINVAL;
	}
	i2c->dev = bus;
	if (dev_read_bool(i2c->dev, "add-nostop"))
		i2c->quirks |= I2C_QUIRK_NEED_NOSTOP;

	return 0;
}

static int meson_i2c_ofdata_to_platdata(struct udevice *dev)
{
	struct meson_i2c *i2c = dev_get_priv(dev);

	i2c->regs = dev_read_addr_ptr(dev);
	debug("i2c->reg %p\n", i2c->regs);

	return 0;
}

static const struct meson_i2c_data i2c_meson_data = {
	.clkin_rate = MESON_I2C_CLK_RATE,
	.xfer_done_bits = TRANS_DONE,
	.xfer_err_bits = TRANS_ERROR,
};

static const struct meson_i2c_data i2c_meson_data_a9 = {
	.clkin_rate = MESON_I2C_CLK_RATE,
	.xfer_done_bits = A9_TRANS_DONE,
	.xfer_err_bits = A9_TRANS_ERROR,
};

static const struct dm_i2c_ops meson_i2c_ops = {
	.xfer          = meson_i2c_xfer,
	.set_bus_speed = meson_i2c_set_bus_speed,
};

static const struct udevice_id meson_i2c_ids[] = {
	{ .compatible = "amlogic,meson-i2c-v2", .data = (long)&i2c_meson_data },
	{ .compatible = "amlogic,meson-i2c-v2-1", .data = (long)&i2c_meson_data_a9 },
	{ }
};

U_BOOT_DRIVER(i2c_meson_v2) = {
	.name = "i2c_meson_v2",
	.id   = UCLASS_I2C,
	.of_match = meson_i2c_ids,
	.of_to_plat = meson_i2c_ofdata_to_platdata,
	.probe = meson_i2c_probe,
	.priv_auto = sizeof(struct meson_i2c),
	.ops = &meson_i2c_ops,
};
