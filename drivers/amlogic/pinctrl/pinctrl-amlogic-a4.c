// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2025 Amlogic, Inc. All rights reserved.
 */

#include <dm.h>
#include <log.h>
#include <malloc.h>
#include <asm/global_data.h>
#include <dm/device-internal.h>
#include <dm/device_compat.h>
#include <dm/lists.h>
#include <dm/pinctrl.h>
#include <fdt_support.h>
#include <linux/bitops.h>
#include <linux/err.h>
#include <linux/io.h>
#include <linux/libfdt.h>
#include <linux/sizes.h>
#include <linux/string.h>
#include <asm/gpio.h>
#include <dm/devres.h>
#include <linux/ioport.h>
#include <dt-bindings/amlogic/gpio/amlogic,pinctrl.h>

DECLARE_GLOBAL_DATA_PTR;

#define AML_REG_PULLEN		0
#define AML_REG_PULL		1
#define AML_REG_DIR		2
#define AML_REG_OUT		3
#define AML_REG_IN		4
#define AML_REG_DS		5
#define AML_NUM_REG		6

enum aml_pinconf_drv {
	PINCONF_DRV_500UA,
	PINCONF_DRV_2500UA,
	PINCONF_DRV_3000UA,
	PINCONF_DRV_4000UA,
};

struct aml_pio_control {
	u32 gpio_offset;
	u32 reg_offset[AML_NUM_REG];
	u32 bit_offset[AML_NUM_REG];
};

/*
 * partial bank(subordinate) pins mux config use other bank(main) mux registgers
 * m_bank_id:	the main bank which pin_id from 0, but register bit not from bit 0
 * m_bit_offs:	bit offset the main bank mux register
 * s_bit_offs:	start bit that subordinate bank use mux register
 * sid:         start pin_id of subordinate bank
 * eid:         end pin_id of subordinate bank
 * next:	subordinate bank reused multiple other bank groups.
 */
struct multi_mux {
	unsigned int m_bank_id;
	unsigned int m_bit_offs;
	unsigned int s_bit_offs;
	unsigned int sid;
	unsigned int eid;
	const struct multi_mux *next;
};

struct aml_pctl_data {
	unsigned int number;
	const struct multi_mux *p_mux;
};

struct aml_pmx_func {
	const char	*name;
	const char	**groups;
	unsigned int	ngroups;
};

struct aml_pctl_group {
	const char		*name;
	unsigned int		npins;
	unsigned int		*pins;
	unsigned int		*func;
};

struct aml_pinctrl;
struct aml_gpio_bank {
	const struct driver		*gpio_driver;
	const char			*name;
	int				npins;
	unsigned int			base; //use for pinctrl and gpio desc base
	struct aml_pio_control		pc;
	struct aml_pinctrl		*pctl;
	u32				bank_id;
	u32				mux_bit_offs;
	unsigned int			pin_base;
	void __iomem			*reg_mux;
	void __iomem			*reg_gpio;
	void __iomem			*reg_ds;
	const struct multi_mux		*p_mux;
	ofnode				node;
};

struct aml_pinctrl {
	struct udevice			*dev;
	const char			**names;
	struct aml_gpio_bank		*banks;
	int				nbanks;
	struct aml_pmx_func		*functions;
	int				nfunctions;
	struct aml_pctl_group		*groups;
	int				ngroups;

	const struct aml_pctl_data	*data;

};

static const unsigned int aml_bit_strides[AML_NUM_REG] = {
	1, 1, 1, 1, 1, 2
};

static const unsigned int aml_def_regoffs[AML_NUM_REG] = {
	3, 4, 2, 1, 0, 7
};

static const char *aml_bank_name[] = {
	"GPIOA", "GPIOB", "GPIOC", "GPIOD", "GPIOE", "GPIOF", "GPIOG",
	"GPIOH", "GPIOI", "GPIOJ", "GPIOK", "GPIOL", "GPIOM", "GPION",
	"GPIOO", "GPIOP", "GPIOQ", "GPIOR", "GPIOS", "GPIOT", "GPIOU",
	"GPIOV", "GPIOW", "GPIOX", "GPIOY", "GPIOZ", "GPIODV", "GPIOAO",
	"GPIOCC", "TEST_N", "ANALOG", "GPIODSI", "GPIOMCLK", "GPIOADC"
};

static const struct multi_mux multi_mux_a9[] = {
	{
		.m_bank_id = AMLOGIC_GPIO_C,
		.m_bit_offs = 4,
		.s_bit_offs = 0,
		.sid = (AMLOGIC_GPIO_D << 8) + 16,
		.eid = (AMLOGIC_GPIO_D << 8) + 16,
		.next = &multi_mux_a9[1],
	}, {
		.m_bank_id = AMLOGIC_GPIO_AO,
		.m_bit_offs = 0,
		.s_bit_offs = 52,
		.sid = (AMLOGIC_GPIO_D << 8) + 17,
		.eid = (AMLOGIC_GPIO_D << 8) + 17,
		.next = NULL,
	}, {
		.m_bank_id = AMLOGIC_GPIO_A,
		.m_bit_offs = 0,
		.s_bit_offs = 80,
		.sid = (AMLOGIC_GPIO_Y << 8) + 8,
		.eid = (AMLOGIC_GPIO_Y << 8) + 9,
		.next = NULL,
	}, {
		.m_bank_id = AMLOGIC_GPIO_CC,
		.m_bit_offs = 24,
		.s_bit_offs = 0,
		.sid = (AMLOGIC_GPIO_X << 8) + 16,
		.eid = (AMLOGIC_GPIO_X << 8) + 17,
		.next = NULL,
	},
};

static const struct aml_pctl_data a9_priv_data = {
	.number = ARRAY_SIZE(multi_mux_a9),
	.p_mux = multi_mux_a9,
};

static const struct multi_mux multi_mux_s7[] = {
	{
		.m_bank_id = AMLOGIC_GPIO_CC,
		.m_bit_offs = 24,
		.s_bit_offs = 0,
		.sid = (AMLOGIC_GPIO_X << 8) + 16,
		.eid = (AMLOGIC_GPIO_X << 8) + 19,
		.next = NULL,
	},
};

static const struct aml_pctl_data s7_priv_data = {
	.number = ARRAY_SIZE(multi_mux_s7),
	.p_mux = multi_mux_s7,
};

static const struct multi_mux multi_mux_s6[] = {
	{
		.m_bank_id = AMLOGIC_GPIO_CC,
		.m_bit_offs = 24,
		.s_bit_offs = 0,
		.sid = (AMLOGIC_GPIO_X << 8) + 16,
		.eid = (AMLOGIC_GPIO_X << 8) + 19,
		.next = NULL,
	}, {
		.m_bank_id = AMLOGIC_GPIO_F,
		.m_bit_offs = 4,
		.s_bit_offs = 0,
		.sid = (AMLOGIC_GPIO_D << 8) + 6,
		.eid = (AMLOGIC_GPIO_D << 8) + 6,
		.next = NULL,
	},
};

static const struct aml_pctl_data s6_priv_data = {
	.number = ARRAY_SIZE(multi_mux_s6),
	.p_mux = multi_mux_s6,
};

static void aml_update_bits(void __iomem *addr, uint offset, uint mask, uint val)
{
	u32 reg;

	reg = readl(addr + offset);

	reg &= ~mask;

	writel(reg | (val & mask), addr + offset);
}

/* pin_id = ((bank_id) << 8) + (offset) bank_id from 0-30 in amlogic,pinctrl.h
 * pin_base =((bank_id) << 8);
 */
static inline struct aml_gpio_bank *aml_find_bank_by_pid(struct aml_pinctrl *info, int pin_id)
{
	struct aml_gpio_bank *bank = NULL;
	int pin_base;
	int npins;
	int i;

	for (i = 0; i < info->nbanks; i++) {
		pin_base = info->banks[i].pin_base;
		npins = info->banks[i].npins;
		if (pin_id >= pin_base && pin_id < pin_base + npins) {
			bank = &info->banks[i];
			break;
		}
	}

	return bank;
}

/* desc_pin from 0 to npins */
static struct aml_gpio_bank *aml_find_bank_by_desc_pins(struct aml_pinctrl *info, int desc_pin)
{
	struct aml_gpio_bank *bank = NULL;
	int desc_base;
	int npins;
	int i;

	for (i = 0; i < info->nbanks; i++) {
		desc_base = info->banks[i].base;
		npins = info->banks[i].npins;
		if (desc_pin >= desc_base && desc_pin < desc_base + npins) {
			bank = &info->banks[i];
			break;
		}
	}

	return bank;
}

static int aml_pmx_calc_reg_and_offset(struct aml_pinctrl *info,
				       unsigned int pin,
				       unsigned int *reg,
				       unsigned int *offset)
{
	struct aml_gpio_bank *bank = aml_find_bank_by_pid(info, pin);
	unsigned int shift;

	if (!bank)
		return -EINVAL;

	shift = ((pin - bank->pin_base) << 2) + *offset;
	*reg = (shift / 32) * 4;
	*offset = shift % 32;

	return 0;
}

static int aml_pctl_set_function(struct aml_pinctrl *info, int pin_id, int func)
{
	struct aml_gpio_bank *bank = aml_find_bank_by_pid(info, pin_id);
	const struct multi_mux *p_mux;
	unsigned int offset;
	unsigned int shift;
	int i, loop_count;
	unsigned int reg;
	int ret;

	if (!bank)
		return -EINVAL;

	offset = bank->mux_bit_offs;
	/* peculiar mux reg set */
	loop_count = 10;
	p_mux = bank->p_mux;
	while (p_mux && loop_count) {
		if (pin_id >= p_mux->sid && pin_id <= p_mux->eid) {
			bank = NULL;
			for (i = 0; i < info->nbanks; i++) {
				if (info->banks[i].bank_id == p_mux->m_bank_id) {
					bank = &info->banks[i];
					break;
				}
			}

			if (!bank || !bank->reg_mux)
				return -EINVAL;

			shift = ((pin_id - p_mux->sid) << 2) + p_mux->s_bit_offs;
			reg = (shift / 32) * 4;
			offset = shift % 32;
			clrsetbits_le32(bank->reg_mux + reg,
					0xf << offset, (func & 0xf) << offset);
			return 0;
		}
		p_mux = p_mux->next;
		loop_count--;
	}

	/* normal mux reg set */
	if (!bank->reg_mux)
		return 0;

	ret = aml_pmx_calc_reg_and_offset(info, pin_id, &reg, &offset);
	if (ret)
		return ret;

	clrsetbits_le32(bank->reg_mux + reg, 0xf << offset, (func & 0xf) << offset);
	return 0;
}

static int aml_a4_pinmux_get(struct udevice *dev, unsigned int selector, char *buf, int size)
{
	struct aml_pinctrl *info = dev_get_priv(dev);
	const struct multi_mux *p_mux;
	struct aml_gpio_bank *bank;
	struct aml_pctl_group *grp;
	unsigned int pin_id;
	unsigned int shift;
	unsigned int offset;
	unsigned int func;
	unsigned int reg;
	int i, j;
	int ret;

	bank = aml_find_bank_by_desc_pins(info, selector);
	if (!bank || !bank->reg_mux) {
		snprintf(buf, size, "%s (%x)", "Unknown", 0);
		return 0;
	}

	offset = bank->mux_bit_offs;
	pin_id = selector - bank->base + bank->pin_base;

	p_mux = bank->p_mux;
	while (p_mux) {
		if (pin_id >= p_mux->sid && pin_id <= p_mux->eid) {
			bank = NULL;
			for (i = 0; i < info->nbanks; i++) {
				if (info->banks[i].bank_id == p_mux->m_bank_id) {
					bank = &info->banks[i];
					break;
				}
			}

			if (!bank || !bank->reg_mux) {
				snprintf(buf, size, "%s (%x)", "Unknown", 0);
				return 0;
			}

			shift = ((pin_id - p_mux->sid) << 2) + p_mux->s_bit_offs;
			reg = (shift / 32) * 4;
			offset = shift % 32;
			goto get_func;
		}
		p_mux = p_mux->next;
	}

	ret = aml_pmx_calc_reg_and_offset(info, pin_id, &reg, &offset);
	if (ret)
		return ret;
get_func:
	func = (readl(bank->reg_mux + reg) >> offset) & 0xf;

	if (!func) {
		snprintf(buf, size, "%s (%x)", info->names[selector], func);
		return 0;
	}

	for (i = 0; i < info->ngroups; i++) {
		grp = &info->groups[i];
		for (j = 0; j < grp->npins; j++) {
			if (grp->pins[j] == pin_id && grp->func[j] == func) {
				/* skip group- */
				const char *name = grp->name;

				if (!strncmp(name, "group-", 6))
					name += 6;
				snprintf(buf, size, "%s (%x)", name, func);
				return 0;
			}
		}
	}
	/*If pin is not set by uboot api, make it Unhandled */
	snprintf(buf, size, "%s (%x)", "Unhandled", func);

	return 0;
};

static int aml_pmx_set_mux(struct udevice *dev, u32 pinmux_groups)
{
	struct aml_pinctrl *info = dev_get_priv(dev);
	int func, pin_id, ret = 0;

	func = pinmux_groups & 0xff;
	pin_id = pinmux_groups >> 8;

	ret = aml_pctl_set_function(info, pin_id, func);
	if (ret < 0)
		return ret;

	return pin_id;
}

static int aml_calc_reg_and_bit(struct aml_gpio_bank *bank,
				unsigned int pin_id,
				unsigned int reg_type,
				unsigned int *reg, unsigned int *bit)
{

	*bit = (pin_id - bank->pin_base) * aml_bit_strides[reg_type]
		+ bank->pc.bit_offset[reg_type];
	*reg = (bank->pc.reg_offset[reg_type] + (*bit / 32)) * 4;
	*bit &= 0x1f;

	return 0;
}

static int aml_pinconf_disable_bias(struct aml_pinctrl *info,
				    unsigned int pin)
{
	struct aml_gpio_bank *bank;
	unsigned int reg, bit = 0;

	bank = aml_find_bank_by_pid(info, pin);
	if (!bank)
		return -EINVAL;

	aml_calc_reg_and_bit(bank, pin, AML_REG_PULLEN, &reg, &bit);
	clrbits_le32(bank->reg_gpio + reg, BIT(bit));

	return 0;
}

static int aml_pinconf_enable_bias(struct aml_pinctrl *info, unsigned int pin,
				   bool pull_up)
{
	unsigned int reg, bit, val = 0;
	struct aml_gpio_bank *bank;

	bank = aml_find_bank_by_pid(info, pin);
	if (!bank)
		return -EINVAL;

	aml_calc_reg_and_bit(bank, pin, AML_REG_PULL, &reg, &bit);
	if (pull_up)
		val = BIT(bit);

	aml_update_bits(bank->reg_gpio, reg, BIT(bit), val);

	aml_calc_reg_and_bit(bank, pin, AML_REG_PULLEN, &reg, &bit);
	aml_update_bits(bank->reg_gpio, reg, BIT(bit), BIT(bit));

	return 0;
}

static int aml_pinconf_set_drive_strength(struct aml_pinctrl *info,
					  unsigned int pin,
					  u16 drive_strength_ua)
{
	unsigned int reg, bit, ds_val;
	struct aml_gpio_bank *bank;

	bank = aml_find_bank_by_pid(info, pin);
	if (!bank)
		return -EINVAL;

	if (!bank->reg_ds) {
		dev_err(info->dev, "drive-strength not supported\n");
		return -EOPNOTSUPP;
	}

	aml_calc_reg_and_bit(bank, pin, AML_REG_DS, &reg, &bit);

	if (drive_strength_ua <= 500) {
		ds_val = PINCONF_DRV_500UA;
	} else if (drive_strength_ua <= 2500) {
		ds_val = PINCONF_DRV_2500UA;
	} else if (drive_strength_ua <= 3000) {
		ds_val = PINCONF_DRV_3000UA;
	} else if (drive_strength_ua <= 4000) {
		ds_val = PINCONF_DRV_4000UA;
	} else {
		dev_warn(info->dev, "pin %u: invalid drive-strength : %d , default to 4mA\n",
			 pin, drive_strength_ua);
		ds_val = PINCONF_DRV_4000UA;
	}

	aml_update_bits(bank->reg_ds, reg, 0x3 << bit, ds_val << bit);

	return 0;
}

static int aml_pinconf_set_gpio_bit(struct aml_pinctrl *info,
				    unsigned int pin,
				    unsigned int reg_type,
				    bool arg)
{
	struct aml_gpio_bank *bank;
	unsigned int reg, bit;

	bank = aml_find_bank_by_pid(info, pin);
	if (!bank)
		return -EINVAL;

	aml_calc_reg_and_bit(bank, pin, reg_type, &reg, &bit);
	aml_update_bits(bank->reg_gpio, reg, BIT(bit), arg ? BIT(bit) : 0);

	return 0;
}

static int aml_pinconf_set_output(struct aml_pinctrl *info,
				  unsigned int pin,
				  bool out)
{
	return aml_pinconf_set_gpio_bit(info, pin, AML_REG_DIR, !out);
}

static int aml_pinconf_set_drive(struct aml_pinctrl *info, unsigned int pin, bool high)
{
	return aml_pinconf_set_gpio_bit(info, pin, AML_REG_OUT, high);
}

static int aml_pinconf_set_output_drive(struct aml_pinctrl *info,
					unsigned int pin,
					bool high)
{
	int ret;

	ret = aml_pinconf_set_drive(info, pin, high);
	if (ret)
		return ret;

	return aml_pinconf_set_output(info, pin, true);
}

static int aml_pinconf_set(struct udevice *dev, unsigned int pin,
			   unsigned int param, unsigned int args)
{
	struct aml_pinctrl *info = dev_get_priv(dev);
	int ret;

	switch (param) {
	case PIN_CONFIG_BIAS_DISABLE:
		ret = aml_pinconf_disable_bias(info, pin);
		break;
	case PIN_CONFIG_BIAS_PULL_UP:
		ret = aml_pinconf_enable_bias(info, pin, true);
		break;
	case PIN_CONFIG_BIAS_PULL_DOWN:
		ret = aml_pinconf_enable_bias(info, pin, false);
		break;
	case PIN_CONFIG_DRIVE_STRENGTH_UA:
		ret = aml_pinconf_set_drive_strength(info, pin, args);
		break;
	case PIN_CONFIG_OUTPUT_ENABLE:
		ret = aml_pinconf_set_output(info, pin, args);
		break;
	case PIN_CONFIG_OUTPUT:
		ret = aml_pinconf_set_output_drive(info, pin, args);
		break;
	case PIN_CONFIG_INPUT_ENABLE:
		ret = aml_pinconf_set_output(info, pin, false);
		break;

	default:
		ret = -ENOTSUPP;
	}

	if (ret)
		return ret;

	return 0;
}

static const char *aml_get_pin_name(struct udevice *dev, unsigned int selector)
{
	struct aml_pinctrl *info = dev_get_priv(dev);

	return info->names[selector];
}

static int pinconf_generic_parse_dt_pinmux(ofnode node, struct udevice *dev,
					   unsigned int **pid, unsigned int **pmux,
					   unsigned int *npins)
{
	unsigned int npins_t, i;
	unsigned int *pmux_t;
	unsigned int *pid_t;
	int ret;

	ret = ofnode_read_size(node, "pinmux");
	if (ret < 0) {
		dev_info(dev, "Missing pinmux property\n");
		return ret;
	}

	npins_t = ret / sizeof(u32);
	if (npins_t == 0) {
		dev_info(dev, "pinmux property doesn't have entries\n");
		return -ENODATA;
	}

	if (!pid || !pmux || !npins) {
		dev_err(dev, "parameters error\n");
		return -EINVAL;
	}

	pid_t = calloc(npins_t, sizeof(*pid_t));
	pmux_t = calloc(npins_t, sizeof(*pmux_t));
	if (!pid_t || !pmux_t) {
		dev_err(dev, "calloc memory fail\n");
		return -ENOMEM;
	}

	ret = ofnode_read_u32_array(node, "pinmux", pmux_t, npins_t);
	if (ret) {
		dev_err(dev, "get pinmux value fail\n");
		goto exit;
	}

	for (i = 0; i < npins_t; i++) {
		pid_t[i] = pmux_t[i] >> 8;
		pmux_t[i] = pmux_t[i] & 0xff;
	}
	*pid = pid_t;
	*pmux = pmux_t;
	*npins = npins_t;

	return 0;
exit:
	free(pid_t);
	free(pmux_t);
	return ret;
}

static int aml_pctl_parse_functions(ofnode node,
				    struct aml_pinctrl *info, u32 index,
				    int *grp_index)
{

	struct udevice *dev = info->dev;
	struct aml_pctl_group *grp;
	struct aml_pmx_func *func;
	ofnode subnode;
	int ret, i;

	func = &info->functions[index];
	func->name = ofnode_get_name(node);
	func->ngroups = ofnode_get_child_count(node);
	if (func->ngroups == 0) {
		dev_err(dev, "No groups defined\n");
		return -EINVAL;
	}

	func->groups = calloc(func->ngroups, sizeof(*func->groups));
	if (!func->groups)
		return -ENOMEM;

	i = 0;
	ofnode_for_each_subnode(subnode, node) {
		func->groups[i++] = ofnode_get_name(subnode);
		grp = &info->groups[*grp_index];
		grp->name = ofnode_get_name(subnode);
		*grp_index += 1;
		ret = pinconf_generic_parse_dt_pinmux(subnode, dev, &grp->pins,
						      &grp->func, &grp->npins);
		if (ret) {
			dev_err(dev, "function :%s, groups:%s fail\n", func->name,
				ofnode_get_name(subnode));
			return ret;
		}
	}
	debug("Function[%d\t name:%s,\tgroups:%d]\n", index, func->name, func->ngroups);

	return 0;
}

static u32 aml_bank_pins(ofnode node)
{
	struct ofnode_phandle_args of_args;

	if (ofnode_parse_phandle_with_args(node, "gpio-ranges", NULL, 3, 0, &of_args))
		return 0;

	return of_args.args[2];
}

static int aml_bank_number(ofnode node)
{
	struct ofnode_phandle_args of_args;

	if (ofnode_parse_phandle_with_args(node, "gpio-ranges", NULL, 3, 0, &of_args))
		return -EINVAL;

	return of_args.args[1] >> 8;

}

static int aml_count_pins(struct udevice *dev)
{
	ofnode node = dev_ofnode(dev);
	ofnode child;
	int pins = 0;

	ofnode_for_each_subnode(child, node) {
		if (ofnode_read_bool(child, "gpio-controller"))
			pins += aml_bank_pins(child);
	}

	return pins;
}

/*
 * A pinctrl device contains two types of nodes. The one named GPIO
 * bank which includes gpio-controller property. The other one named
 * function which includes one or more pin groups. The pin group
 * include pinmux property(global index in pinctrl dev, and mux vlaue
 * in mux reg) and pin configuration properties.
 */
static void aml_pctl_dt_child_count(struct aml_pinctrl *info, struct udevice *dev)
{
	ofnode subnode;

	ofnode_for_each_subnode(subnode, dev_ofnode(dev)) {
		if (ofnode_read_bool(subnode, "gpio-controller")) {
			info->nbanks++;
		} else {
			info->nfunctions++;
			info->ngroups += ofnode_get_child_count(subnode);
		}
	}
}

static void __iomem *aml_map_resource(unsigned int id, ofnode node, char *name)
{
	struct resource res;
	void __iomem *reg;
	fdt_addr_t paddr;
	fdt_size_t size;
	int ret;

	ret = ofnode_read_resource_byname(node, name, &res);
	if (ret)
		return NULL;

	paddr = res.start;
	size = resource_size(&res);

	reg = (void __iomem *)(uintptr_t)map_physmem(paddr, size, MAP_NOCACHE);
	return reg;
}

static inline int aml_gpio_calc_reg_and_bit(struct aml_gpio_bank *bank,
					    unsigned int reg_type,
					    unsigned int gpio,
					    unsigned int *reg,
					    unsigned int *bit)
{
	*bit = gpio * aml_bit_strides[reg_type] + bank->pc.bit_offset[reg_type];
	*reg = (bank->pc.reg_offset[reg_type] + (*bit / 32)) * 4;
	*bit &= 0x1f;

	return 0;
}

static int aml_a4_gpio_request(struct udevice *dev, unsigned int offset, const char *label)
{
	struct aml_gpio_bank *bank = dev_get_priv(dev);
	struct aml_pinctrl *info = bank->pctl;

	return aml_pctl_set_function(info, bank->pin_base + offset, 0);
}

static int aml_gpio_get_direction(struct udevice *dev, unsigned int offset)
{
	struct aml_gpio_bank *bank = dev_get_priv(dev);
	unsigned int bit, reg, val;

	aml_gpio_calc_reg_and_bit(bank, AML_REG_DIR, offset, &reg, &bit);

	val = readl(bank->reg_gpio + reg);

	return BIT(bit) & val ? GPIOF_INPUT : GPIOF_OUTPUT;
}

static int aml_gpio_direction_input(struct udevice *dev, unsigned int offset)
{
	struct aml_gpio_bank *bank = dev_get_priv(dev);
	unsigned int bit, reg;

	aml_gpio_calc_reg_and_bit(bank, AML_REG_DIR, offset, &reg, &bit);

	aml_update_bits(bank->reg_gpio, reg, BIT(bit), BIT(bit));

	return 0;
}

static int aml_gpio_direction_output(struct udevice *dev, unsigned int offset,
				     int value)
{
	struct aml_gpio_bank *bank = dev_get_priv(dev);
	unsigned int bit, reg;

	aml_gpio_calc_reg_and_bit(bank, AML_REG_OUT, offset, &reg, &bit);
	aml_update_bits(bank->reg_gpio, reg, BIT(bit), value ? BIT(bit) : 0);

	aml_gpio_calc_reg_and_bit(bank, AML_REG_DIR, offset, &reg, &bit);
	aml_update_bits(bank->reg_gpio, reg, BIT(bit), 0);

	return 0;
}

static int aml_gpio_set(struct udevice *dev, unsigned int offset, int value)
{
	struct aml_gpio_bank *bank = dev_get_priv(dev);
	unsigned int bit, reg;

	aml_gpio_calc_reg_and_bit(bank, AML_REG_OUT, offset, &reg, &bit);

	aml_update_bits(bank->reg_gpio, reg, BIT(bit), value ? BIT(bit) : 0);

	return 0;
}

static int aml_gpio_get(struct udevice *dev, unsigned int offset)
{
	struct aml_gpio_bank *bank = dev_get_priv(dev);
	unsigned int reg, bit, val;

	aml_gpio_calc_reg_and_bit(bank, AML_REG_IN, offset, &reg, &bit);
	val = readl(bank->reg_gpio + reg);

	return !!(val & BIT(bit));
}

static void init_bank_register_bit(struct aml_pinctrl *info,
				   struct aml_gpio_bank *bank)
{
	const struct aml_pctl_data *data = info->data;
	const struct multi_mux *p_mux;
	int i;

	for (i = 0; i < AML_NUM_REG; i++) {
		bank->pc.reg_offset[i] = aml_def_regoffs[i];
		bank->pc.bit_offset[i] = 0;
	}

	bank->mux_bit_offs = 0;

	if (data) {
		for (i = 0; i < data->number; i++) {
			p_mux = &data->p_mux[i];
			if (bank->bank_id == p_mux->m_bank_id) {
				bank->mux_bit_offs = p_mux->m_bit_offs;
				break;
			}
			if (p_mux->sid >> 8 == bank->bank_id) {
				bank->p_mux = p_mux;
				break;
			}
		}
	}
}

static char *devm_kvasprintf(struct udevice *dev, gfp_t gfp, const char *fmt, va_list ap)
{
	unsigned int len;
	char *p;
	va_list aq;

	va_copy(aq, ap);
	len = vsnprintf(NULL, 0, fmt, aq);
	va_end(aq);

	p = devm_kmalloc(dev, len + 1, gfp);
	if (!p)
		return NULL;

	vsnprintf(p, len + 1, fmt, ap);

	return p;
}

static char *devm_kasprintf(struct udevice *dev, gfp_t gfp, const char *fmt, ...)
{
	va_list ap;
	char *p;

	va_start(ap, fmt);
	p = devm_kvasprintf(dev, gfp, fmt, ap);
	va_end(ap);

	return p;
}

static int aml_gpio_probe(struct udevice *dev)
{
	struct aml_gpio_bank *bank = dev_get_priv(dev);
	struct gpio_dev_priv *uc_priv;

	uc_priv = dev_get_uclass_priv(dev);

	uc_priv->bank_name = devm_kasprintf(dev, GFP_KERNEL, "%s_", bank->name);
	if (!uc_priv->bank_name)
		return -ENOMEM;

	uc_priv->gpio_count = bank->npins;

	return 0;
}

static const struct dm_gpio_ops aml_a4_gpio_ops = {
	.request		= aml_a4_gpio_request,
	.set_value		= aml_gpio_set,
	.get_value		= aml_gpio_get,
	.get_function		= aml_gpio_get_direction,
	.direction_input	= aml_gpio_direction_input,
	.direction_output	= aml_gpio_direction_output,
};

U_BOOT_DRIVER(aml_a4_gpio) = {
	.name	= "aml-a4-gpio",
	.id	= UCLASS_GPIO,
	.probe	= aml_gpio_probe,
	.ops	= &aml_a4_gpio_ops,
};

static int aml_gpiolib_register_bank(struct aml_pinctrl *info, int bank_nr, ofnode subnode)
{
	struct aml_gpio_bank *bank = &info->banks[bank_nr];
	struct udevice *dev = info->dev;
	int ret = 0;

	ret = aml_bank_number(subnode);
	if (ret < 0 || ret >= ARRAY_SIZE(aml_bank_name)) {
		dev_err(dev, "get num=%d bank identity fail\n", bank_nr);
		return -EINVAL;
	}
	bank->bank_id = ret;

	bank->reg_mux = aml_map_resource(bank->bank_id, subnode, "mux");
	if (IS_ERR_OR_NULL(bank->reg_mux)) {
		if (bank->bank_id == AMLOGIC_GPIO_TEST_N ||
		    bank->bank_id == AMLOGIC_GPIO_ANALOG)
			bank->reg_mux = NULL;
		else
			return -ENOENT;
	}

	bank->reg_gpio = aml_map_resource(bank->bank_id, subnode, "gpio");
	if (IS_ERR_OR_NULL(bank->reg_gpio))
		return -ENOENT;

	init_bank_register_bit(info, bank);
	bank->reg_ds = aml_map_resource(bank->bank_id, subnode, "ds");
	if (IS_ERR_OR_NULL(bank->reg_ds)) {
		dev_dbg(info->dev, "ds registers not found - skipping\n");
		/* not support ds function, make it NULL */
		if (ofnode_read_bool(subnode, "no-ds"))
			bank->reg_ds = NULL;
		else
			bank->reg_ds = bank->reg_gpio;
	} else {
		/* if a bank do have an independent ds reg,
		 * no need offset from in reg
		 */
		bank->pc.reg_offset[AML_REG_DS] = 1;
	}

	bank->name = aml_bank_name[bank->bank_id];
	bank->npins = aml_bank_pins(subnode);
	bank->pin_base = bank->bank_id << 8;
	bank->node = subnode;
	bank->gpio_driver = DM_DRIVER_REF(aml_a4_gpio);
	bank->pctl = info;

	debug("bank->name: %s, bank->pin_base %d , bank->npins %d\n",
	       bank->name, bank->pin_base, bank->npins);

	return 0;
}

static int aml_pctl_probe_dt(struct udevice *dev)
{
	struct aml_pinctrl *info = dev_get_priv(dev);
	int i = 0, j = 0, k = 0, bank;
	int grp_index = 0;
	ofnode subnode;
	int ret = 0;
	int npins;

	aml_pctl_dt_child_count(info, dev);
	if (!info->nbanks) {
		debug("you need at least one gpio bank\n");
		return -EINVAL;
	}

	debug("nfunctions = %d\n", info->nfunctions);
	debug("ngroups = %d\n", info->ngroups);
	debug("nbanks = %d\n", info->nbanks);

	npins = aml_count_pins(dev);

	info->functions = calloc(info->nfunctions, sizeof(*info->functions));
	info->groups = calloc(info->ngroups, sizeof(*info->groups));
	info->banks = calloc(info->nbanks, sizeof(*info->banks));
	info->names = calloc(npins, sizeof(char *));

	if (!info->functions || !info->groups || !info->banks || !info->names)
		return -ENOMEM;

	bank = 0;
	ofnode_for_each_subnode(subnode, dev_ofnode(dev)) {
		if (ofnode_read_bool(subnode, "gpio-controller")) {
			const char *bank_name = NULL;
			ret = aml_gpiolib_register_bank(info, bank, subnode);
			if (ret)
				return ret;
			info->banks[bank].base = k;
			bank_name = info->banks[bank].name;
			for (j = 0; j < info->banks[bank].npins; j++)
				info->names[j + k] = devm_kasprintf(dev, GFP_KERNEL,
								    "%s_%d",
								    bank_name, j);
			k += j;
			bank++;
		} else {
			ret = aml_pctl_parse_functions(subnode, info, i++, &grp_index);
			if (ret)
				return ret;
		}
	}

	return ret;
}

static int aml_pctl_probe(struct udevice *dev)
{
	struct aml_pinctrl *info = dev_get_priv(dev);
	struct uclass_driver *drv;
	struct udevice *gpio_dev = NULL;
	int ret, i;

	info->dev = dev;
	info->data = (const struct aml_pctl_data *)dev_get_driver_data(dev);

	ret = aml_pctl_probe_dt(dev);
	if (ret)
		return ret;

	drv = lists_uclass_lookup(UCLASS_GPIO);
	if (!drv) {
		puts("Cannot find GPIO driver\n");
		return -ENOENT;
	}

	for (i = 0; i < info->nbanks; i++) {
		ret = device_bind(dev, info->banks[i].gpio_driver, info->banks[i].name, NULL,
		    info->banks[i].node, &gpio_dev);
		if (!ret)
			dev_set_priv(gpio_dev, &info->banks[i]);
		else
			dev_warn(dev, "Can not register bank %s\n", info->banks[i].name);
	}

	return 0;
}

/* make it probe in early stage, no need to active manually any more */
static int aml_pinctrl_bind(struct udevice *dev)
{
	dev_or_flags(dev, DM_FLAG_PROBE_AFTER_BIND);
	return 0;
}

static const struct udevice_id aml_a4_pinctrl_dt_match[] = {
	{
		.compatible = "amlogic,pinctrl-a4",
	},
	{
		.compatible = "amlogic,pinctrl-a9",
		.data = (ulong)&a9_priv_data,
	},
	{
		.compatible = "amlogic,pinctrl-s7",
		.data = (ulong)&s7_priv_data,
	},
	{
		.compatible = "amlogic,pinctrl-s6",
		.data = (ulong)&s6_priv_data,
	},
	{ },
};

const struct pinconf_param aml_a4_pinconf_params[] = {
	{ "bias-disable", 		PIN_CONFIG_BIAS_DISABLE, 	0 },
	{ "bias-pull-up", 		PIN_CONFIG_BIAS_PULL_UP, 	1 },
	{ "bias-pull-down", 		PIN_CONFIG_BIAS_PULL_DOWN, 	1 },
	{ "input-enable", 		PIN_CONFIG_INPUT_ENABLE, 	1 },
	{ "output-high", 		PIN_CONFIG_OUTPUT, 		1 },
	{ "output-low", 		PIN_CONFIG_OUTPUT,		0 },
	{ "drive-strength-microamp",	PIN_CONFIG_DRIVE_STRENGTH_UA, 	0 },
};

const struct pinctrl_ops aml_a4_pinctrl_ops = {
	.pinconf_num_params 	= ARRAY_SIZE(aml_a4_pinconf_params),
	.set_state 		= pinctrl_generic_set_state,
	.pinconf_params 	= aml_a4_pinconf_params,
	.get_pin_muxing		= aml_a4_pinmux_get,
	.get_pin_name 		= aml_get_pin_name,
	.pinmux_property_set 	= aml_pmx_set_mux,
	.pinconf_set		= aml_pinconf_set,
	.get_pins_count 	= aml_count_pins,
};

U_BOOT_DRIVER(aml_a4_pinctrl) = {
	.name			= "aml-a4-pinctrl",
	.id			= UCLASS_PINCTRL,
	.of_match		= of_match_ptr(aml_a4_pinctrl_dt_match),
	.probe			= aml_pctl_probe,
	.priv_auto		= sizeof(struct aml_pinctrl),
	.bind			= aml_pinctrl_bind,
	.ops 			= &aml_a4_pinctrl_ops,
};

MODULE_AUTHOR("Xianwei Zhao <xianwei.zhao@amlogic.com>");
MODULE_DESCRIPTION("Pin controller and GPIO driver for Amlogic SoC");
