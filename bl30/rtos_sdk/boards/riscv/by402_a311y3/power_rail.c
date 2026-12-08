/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * by402_a311y3 rail transport: IP6232 over I2C, self contained.
 *
 * Rail map (schematic BY402/A311Y3):
 *   DCDC1 = VDD_A55   DCDC2 = VDD_A78
 *   DCDC3+DCDC4 parallel = VDD_EE (DC3 master, only DC3 regs matter)
 *   DCDC5 = VDD_GPU   DCDC6 = VDD_DDR
 *
 * Only the DCDC subset is used by the STR flow; the LDO rails are
 * exposed through the same rail API so the board can trim LDO
 * voltages or gate LDO loads early in boot.
 */

#include <stdio.h>
#include "FreeRTOS.h"
#include "power_rail.h"
#include "gpio.h"
#include <i2c_v2.h>

/* i2c transport: I2C C on GPIOAO_6/7 func2, PMIC at 0x30, 100kHz */
#define IP6232_I2C_PORT		2
#define IP6232_I2C_SPEED	100000
#define IP6232_I2C_ADDR		0x30

#define IP6232_REG_PAGE_SEL	0xFF
#define IP6232_PAGE_LOW		0x00
#define IP6232_PAGE_HIGH	0x0A
#define IP6232_HIGH_PAGE_BASE	0x100

#define IP6232_REG_POFF_CTL0	0x00
#define IP6232_POFF_EN		(1 << 1)	/* write-1 self-clear */

/* power key / PMIC interrupt */
#define IP6232_REG_PMU_INT_MASK		0x34	/* 1 = masked, reset 0xFF */
#define IP6232_REG_PWRKEY_STATUS	0x3C	/* bit7 = pwrkey flag */
#define IP6232_REG_PWRONOFF_PENDING	0x3D	/* bit1 short, bit0 long, W1C */
#define IP6232_REG_PMU_CTL0		0x3E	/* bit5/bit4 = wk enable */
#define IP6232_PWRKEY_INT_FLAGS		0x03
#define IP6232_PWRKEY_WK_EN		0x30

/* rail power mode: 1 = ECO (low Iq), 0 = normal */
#define IP6232_REG_DCDC_MODE_SEL(id)	(0x27 + ((id) - 1) / 2)	/* 0x27..0x2C */
#define IP6232_DCDC_MODE_MASK		(BIT(2) | BIT(5))	/* odd/even ch MODE bit */
#define IP6232_REG_LDO_MODE_SEL0	0x2D			/* LDO1~8, 1 bit each */
#define IP6232_REG_LDO_MODE_SEL1	0x2E			/* LDO9~11, bit0~2 */

/*
 * Injoinic IP6232 register map macros, kept identical to the BL33
 * definitions in bl33/v2025 .../arch-a9/timing.h so both stages share
 * one source of truth (here they take the enum ip6232_chan value, the
 * channel number is recovered by subtracting the enum base). BUCK1~8/10
 * VSET: 562.5mV + sel*12.5mV, 6bit. LDO VSET lives on the high page;
 * LDO8 shares 0x127 with LDO7 (low/high nibble).
 */
#define IP6232_BUCK_VSET(buck)	(0x53 + (buck))
/* logical address 0x121..0x12a, >= 0x100 so the access helpers
 * auto-switch to the high page; LDO7/LDO8 share 0x127
 */
#define IP6232_LDO_VSET(ldo)					\
	(0x121 + ((ldo) - IP6232_LDO1 -				\
		  ((ldo) >= IP6232_LDO8 ? 1 : 0)))

/*
 * LDO VSET ranges (mirror kernel ip6232.c linear ranges):
 *   LDO1~4 : 550mV + sel*12.5mV, 6bit (0x0~0x24, max 1.0V)
 *   LDO5~6 : 650mV + sel*25mV,   6bit (0x0~0x2e, max 1.8V)
 *   LDO9~11: 1000mV + sel*25mV,  7bit (0x0~0x5c, max 3.3V)
 * base/step in 0.1mV units.
 */
#define IP6232_LDO_BASE(ldo)	(((ldo) <= IP6232_LDO4) ? 5500 : \
				 ((ldo) <= IP6232_LDO6) ? 6500 : 10000)
#define IP6232_LDO_STEP(ldo)	(((ldo) <= IP6232_LDO4) ? 125 : 250)
#define IP6232_LDO_FMASK(ldo)	(((ldo) <= IP6232_LDO6) ? 0x3F : 0x7F)
/* voltage (mV) -> VSET sel, round UP like kernel regulator core
 * (never below the requested voltage)
 */
#define IP6232_LDO_SEL(ldo, mv)					\
	(((((mv) * 10 - IP6232_LDO_BASE(ldo)) +			\
	   IP6232_LDO_STEP(ldo) - 1) / IP6232_LDO_STEP(ldo)))

/*
 * VSET range differs per buck (see kernel driver):
 *   BUCK1~6,8,10: 562.5mV + sel*12.5mV, 6bit
 *   BUCK7       : 450mV + sel*12.5mV, usable window 0x09~0x3c
 *   BUCK9,11    : 650mV   + sel*12.5mV, 7bit (max 2.1V)
 *   BUCK12      : 1500mV  + sel*25mV,   7bit (max 3.3V)
 */
#define IP6232_BUCK_BASE(buck)	(((buck) == IP6232_BUCK9 ||		\
				  (buck) == IP6232_BUCK11) ? 6500 :	\
				 ((buck) == IP6232_BUCK12 ? 15000 :	\
				 ((buck) == IP6232_BUCK7 ? 4500 : 5625)))
#define IP6232_BUCK_STEP(buck)	((buck) == IP6232_BUCK12 ? 250 : 125)
#define IP6232_BUCK_SEL(buck, mv)					\
	(((((mv) * 10 - IP6232_BUCK_BASE(buck)) +			\
	   IP6232_BUCK_STEP(buck) - 1) / IP6232_BUCK_STEP(buck)))

/* enable registers, not covered by the BL33 macro set */
#define IP6232_REG_DCDC_EN0	0x05
#define IP6232_REG_DCDC_EN1	0x06
#define IP6232_REG_LDO_EN0	0x07	/* bit0~7 = LDO1~LDO8 */
#define IP6232_REG_LDO_EN1	0x08	/* bit0~2 = LDO9~LDO11 */

/*
 * IP6232 channels, datasheet numbering, 1-based. BUCK and LDO share
 * one enum, 1~12 = BUCK, 13~23 = LDO1~11; the LDO range starts at
 * IP6232_LDO1 so rail_is_ldo() is just a range compare.
 */
enum ip6232_chan {
	IP6232_BUCK1 = 1,
	IP6232_BUCK2,
	IP6232_BUCK3,
	IP6232_BUCK4,
	IP6232_BUCK5,
	IP6232_BUCK6,
	IP6232_BUCK7,
	IP6232_BUCK8,
	IP6232_BUCK9,
	IP6232_BUCK10,
	IP6232_BUCK11,
	IP6232_BUCK12,
	IP6232_BUCK_MAX = IP6232_BUCK12,
	IP6232_LDO1 = 13,
	IP6232_LDO2,
	IP6232_LDO3,
	IP6232_LDO4,
	IP6232_LDO5,
	IP6232_LDO6,
	IP6232_LDO7,
	IP6232_LDO8,
	IP6232_LDO9,
	IP6232_LDO10,
	IP6232_LDO11,
	IP6232_LDO_MAX = IP6232_LDO11,
};

#define IP6232_DCDC_VSET_MAX_SEL	0x33	/* BUCK field max */

/*
 * Semantic rail -> IP6232 channel map. One entry per enum aml_rail in
 * order; chan = 0 means the rail is not driven on this board.
 */
static const uint8_t rail_map[RAIL_MAX] = {
	[RAIL_VDDCPU_A55]	= IP6232_BUCK1,
	[RAIL_VDDCPU_A78]	= IP6232_BUCK2,
	[RAIL_VDDEE]		= IP6232_BUCK3,	/* DCDC3+4 parallel pair, */
	/* only ever drive BUCK3 */
	[RAIL_VDDGPU]		= IP6232_BUCK5,
	[RAIL_VDDDDR]		= IP6232_BUCK6,
	[RAIL_VDDGPU_SRAM]	= IP6232_LDO2,
	[RAIL_VDDCPU_A78_SRAM]	= IP6232_LDO3,
	[RAIL_VDDCPU_A55_SRAM]	= IP6232_LDO4,
	[RAIL_VDDIO_Z]		= IP6232_LDO10,
};

static int rail_chan(enum aml_rail rail)
{
	if (rail >= RAIL_MAX)
		return -1;
	return rail_map[rail];
}

static int rail_is_ldo(enum aml_rail rail)
{
	return rail_chan(rail) >= IP6232_LDO1;
}

static struct xI2cModule ip6232_i2c = {
	.I2C_Module_id = IP6232_I2C_PORT,
	.I2C_Mode = I2C_MODE_MASTER,
	.irq_num = 0,
};

static int ip6232_ready;

void pm_rail_init(void)
{
	int ret;

	/* The S3 sequencer may reset the AO pinmux, so re-assert on
	 * every STR enter/exit. PMIC_I2C_C is pulled up externally on
	 * the board, the internal bias would pull to VDDIO_AO and can
	 * not meet the IP6232 VIH, so keep it disabled and only set
	 * the drive strength.
	 */
	xPinmuxSet(GPIOAO_7, PIN_FUNC2);
	xPinmuxSet(GPIOAO_6, PIN_FUNC2);
	ret = xPinconfSet(GPIOAO_7, PINF_CONFIG_DRV_STRENGTH_3);
	ret |= xPinconfSet(GPIOAO_6, PINF_CONFIG_DRV_STRENGTH_3);
	if (ret < 0)
		printf("ip6232: pinconf fail\n");
	if (xI2cPortInit(&ip6232_i2c) < 0) {
		printf("ip6232: i2c port init fail\n");
		return;
	}

	/* The S3 sequencer may leave the chip on PAGE2, so force PAGE1
	 * before any low-page access.
	 */
	{
		uint8_t page = IP6232_PAGE_LOW;

		if (xI2cMesonWrite(&ip6232_i2c, IP6232_I2C_ADDR,
				   IP6232_REG_PAGE_SEL, &page, 1) < 0)
			printf("ip6232: page select fail\n");
	}

	ip6232_ready = 1;
}

static int ip6232_write(uint16_t reg, uint8_t val)
{
	int ret;

	if (reg >= IP6232_HIGH_PAGE_BASE) {
		uint8_t page = IP6232_PAGE_HIGH;

		ret = xI2cMesonWrite(&ip6232_i2c, IP6232_I2C_ADDR,
				     IP6232_REG_PAGE_SEL, &page, 1);
		if (ret < 0)
			return ret;
		ret = xI2cMesonWrite(&ip6232_i2c, IP6232_I2C_ADDR,
				     (uint8_t)(reg - IP6232_HIGH_PAGE_BASE),
				     &val, 1);
		page = IP6232_PAGE_LOW;
		if (xI2cMesonWrite(&ip6232_i2c, IP6232_I2C_ADDR,
				   IP6232_REG_PAGE_SEL, &page, 1) < 0)
			printf("ip6232: page restore fail\n");
		return ret;
	}

	return xI2cMesonWrite(&ip6232_i2c, IP6232_I2C_ADDR, (uint8_t)reg,
			      &val, 1);
}
static int ip6232_read(uint16_t reg, uint8_t *val)
{
	int ret;

	if (reg >= IP6232_HIGH_PAGE_BASE) {
		uint8_t page = IP6232_PAGE_HIGH;

		ret = xI2cMesonWrite(&ip6232_i2c, IP6232_I2C_ADDR,
				     IP6232_REG_PAGE_SEL, &page, 1);
		if (ret < 0)
			return ret;
		ret = xI2cMesonRead(&ip6232_i2c, IP6232_I2C_ADDR,
				    (uint8_t)(reg - IP6232_HIGH_PAGE_BASE),
				    val, 1);
		page = IP6232_PAGE_LOW;
		if (xI2cMesonWrite(&ip6232_i2c, IP6232_I2C_ADDR,
				   IP6232_REG_PAGE_SEL, &page, 1) < 0)
			printf("ip6232: page restore fail\n");
		return ret;
	}

	return xI2cMesonRead(&ip6232_i2c, IP6232_I2C_ADDR, (uint8_t)reg,
			     val, 1);
}

static int ip6232_update_bits(uint16_t reg, uint8_t mask, uint8_t val)
{
	uint8_t tmp, orig;
	int ret;

	ret = ip6232_read(reg, &orig);
	if (ret < 0)
		return ret;

	tmp = (uint8_t)((orig & ~mask) | (val & mask));
	if (tmp == orig)
		return 0;

	return ip6232_write(reg, tmp);
}

static int ip6232_buck_enable(int chan, int on)
{
	uint16_t reg = chan <= IP6232_BUCK8 ?
		       IP6232_REG_DCDC_EN0 : IP6232_REG_DCDC_EN1;
	uint8_t bit = (uint8_t)(1 << ((chan - IP6232_BUCK1) & 7));

	return ip6232_update_bits(reg, bit, on ? bit : 0);
}

static int ip6232_ldo_enable(int chan, int on)
{
	uint16_t reg = chan <= IP6232_LDO8 ?
		       IP6232_REG_LDO_EN0 : IP6232_REG_LDO_EN1;
	uint8_t bit = (uint8_t)(1 << ((chan - IP6232_LDO1) & 7));

	return ip6232_update_bits(reg, bit, on ? bit : 0);
}

static int rail_enable(enum aml_rail rail, int on)
{
	int chan = rail_chan(rail);
	int ret;

	if (!ip6232_ready || chan <= 0)
		return -1;

	if (rail_is_ldo(rail))
		return ip6232_ldo_enable(chan, on);

	ret = ip6232_buck_enable(chan, on);

	return ret;
}

int pm_rail_set_voltage(enum aml_rail rail, int mv)
{
	int chan = rail_chan(rail);
	int code;

	if (!ip6232_ready || chan <= 0)
		return -1;

	if (rail_is_ldo(rail)) {
		code = IP6232_LDO_SEL(chan, mv);
		if (code > IP6232_LDO_FMASK(chan))
			code = IP6232_LDO_FMASK(chan);
		printf("ip6232: LDO%d set %dmV (sel 0x%x)\n",
		       chan - IP6232_LDO1 + 1, mv, code);
		return ip6232_write(IP6232_LDO_VSET(chan), (uint8_t)code);
	}

	code = IP6232_BUCK_SEL(chan, mv);
	if (code > IP6232_DCDC_VSET_MAX_SEL)
		code = IP6232_DCDC_VSET_MAX_SEL;
	printf("ip6232: DCDC%d set %dmV (sel 0x%x)\n", chan, mv, code);

	return ip6232_write(IP6232_BUCK_VSET(chan), (uint8_t)code);
}

int pm_rail_get_voltage(enum aml_rail rail, int *mv)
{
	int chan = rail_chan(rail);
	uint8_t sel;
	int ret;

	if (!ip6232_ready || chan <= 0 || !mv)
		return -1;

	if (rail_is_ldo(rail)) {
		ret = ip6232_read(IP6232_LDO_VSET(chan), &sel);
		if (ret < 0)
			return ret;
		*mv = (IP6232_LDO_BASE(chan) +
		       IP6232_LDO_STEP(chan) * sel + 5) / 10;
		return 0;
	}

	ret = ip6232_read(IP6232_BUCK_VSET(chan), &sel);
	if (ret < 0)
		return ret;

	*mv = (IP6232_BUCK_BASE(chan) +
	       IP6232_BUCK_STEP(chan) * sel + 5) / 10;

	return 0;
}

int pm_rail_on(enum aml_rail rail)
{
	/* Only re-enable the output stage. VSET keeps whatever BL2/ACS
	 * or the kernel DVFS last wrote, so the rail comes back at the
	 * pre-suspend voltage. Cold boot and real poweroff go through
	 * the BL2 init table, not this path.
	 */
	return rail_enable(rail, 1);
}

int pm_rail_off(enum aml_rail rail)
{
	return rail_enable(rail, 0);
}

void pm_rail_dump_regs(void)
{
	enum ip6232_chan chan;
	uint8_t en0 = 0, en1 = 0, len0 = 0, len1 = 0, poff = 0, sel;
	int mv, en, ret;

	if (!ip6232_ready) {
		printf("rail dump: i2c not ready\n");
		return;
	}

	ret = ip6232_read(IP6232_REG_DCDC_EN0, &en0);
	ret |= ip6232_read(IP6232_REG_DCDC_EN1, &en1);
	ret |= ip6232_read(IP6232_REG_LDO_EN0, &len0);
	ret |= ip6232_read(IP6232_REG_LDO_EN1, &len1);
	ret |= ip6232_read(IP6232_REG_POFF_CTL0, &poff);
	if (ret < 0) {
		printf("rail dump: i2c read err\n");
		return;
	}

	printf("POFF 0x%02x DCREN 0x%02x/0x%02x LDOEN 0x%02x/0x%02x\n",
	       poff, en0, en1, len0, len1);

	for (chan = IP6232_BUCK1; chan <= IP6232_BUCK_MAX; chan++) {
		ret = ip6232_read(IP6232_BUCK_VSET(chan), &sel);
		if (ret < 0) {
			printf("DC%d: read err\n", chan);
			continue;
		}
		en = !!(chan <= IP6232_BUCK8 ?
			(en0 & (1 << ((chan - IP6232_BUCK1) & 7))) :
			(en1 & (1 << ((chan - IP6232_BUCK1) & 7))));
		mv = (IP6232_BUCK_BASE(chan) +
		      IP6232_BUCK_STEP(chan) * sel + 5) / 10;
		printf("DC%d: sel 0x%02x en %d %d mV\n", chan, sel, en, mv);
	}

	for (chan = IP6232_LDO1; chan <= IP6232_LDO_MAX; chan++) {
		ret = ip6232_read(IP6232_LDO_VSET(chan), &sel);
		if (ret < 0) {
			printf("LDO%d: read err\n", chan - IP6232_LDO1 + 1);
			continue;
		}
		en = !!(chan <= IP6232_LDO8 ?
			(len0 & (1 << ((chan - IP6232_LDO1) & 7))) :
			(len1 & (1 << ((chan - IP6232_LDO1) & 7))));
		mv = (IP6232_LDO_BASE(chan) +
		      IP6232_LDO_STEP(chan) * sel + 5) / 10;
		printf("LDO%d: sel 0x%02x en %d %d mV\n",
		       chan - IP6232_LDO1 + 1, sel, en, mv);
	}
}

void pm_rail_power_off(void)
{
	/* strobe POFF_EN so the PMIC runs the S1->S3 power-down sequence
	 * and cuts all rails. Write-1 self-clearing, keep it a bare
	 * write, never a read-modify-write.
	 */
	if (!ip6232_ready)
		return;

	ip6232_write(IP6232_REG_POFF_CTL0, IP6232_POFF_EN);
}

#define IP6232_REG_INT_MASK_BASE	0x34
/* 0x34~0x38: PMU/chg/therm/... interrupt mask groups (check the
 * IP6232 register map before extending further)
 */
#define IP6232_REG_INT_MASK_NUM		5
/* 0x39~0x3D: matching pending/status groups, 0x3D = PWRONOFF */
#define IP6232_REG_INT_PENDING_BASE	0x39
#define IP6232_REG_INT_PENDING_NUM	5

static uint8_t int_mask_backup[IP6232_REG_INT_MASK_NUM];

/*
 * Suspend-side INT masking: back up every interrupt mask register and
 * mask all groups except the power key short/long press bits, so the
 * shared INT line can only be pulled low by a key press while the
 * PMIC sits in S2 (I2C unreachable, source cannot be resolved there).
 */
int pm_rail_int_mask_suspend(void)
{
	int i, ret;

	if (!ip6232_ready)
		return -1;

	for (i = 0; i < IP6232_REG_INT_MASK_NUM; i++) {
		ret = ip6232_read(IP6232_REG_INT_MASK_BASE + i,
				  &int_mask_backup[i]);
		if (ret < 0)
			return ret;
		ret = ip6232_write(IP6232_REG_INT_MASK_BASE + i,
				   (i == 0) ?
				   (uint8_t)(int_mask_backup[0] &
					     ~IP6232_PWRKEY_INT_FLAGS) :
				   0xFF);
		if (ret < 0)
			return ret;
	}
	return 0;
}

int pm_rail_int_mask_resume(void)
{
	int i, ret;

	if (!ip6232_ready)
		return -1;

	/* restore the AP's mask configuration */
	for (i = 0; i < IP6232_REG_INT_MASK_NUM; i++) {
		ret = ip6232_write(IP6232_REG_INT_MASK_BASE + i,
				   int_mask_backup[i]);
		if (ret < 0)
			return ret;
	}

	/* drop the pwrkey pending accumulated in S2 */
	ret = ip6232_write(IP6232_REG_PWRONOFF_PENDING,
			   IP6232_PWRKEY_INT_FLAGS);

	/* dump the pending registers (0x39~0x3D) so a non-pwrkey wake
	 * event latched in S2 (masked groups must not pull INT, but
	 * a glitch could) shows up in the log
	 */
	for (i = 0; i < IP6232_REG_INT_PENDING_NUM; i++) {
		uint8_t val;

		if (ip6232_read(IP6232_REG_INT_PENDING_BASE + i, &val) < 0)
			continue;
		printf("ip6232: int pending 0x%02x = 0x%02x\n",
		       IP6232_REG_INT_PENDING_BASE + i, val);
	}
	return ret;
}

int pm_rail_pwrkey_irq_enable(void)
{
	if (!ip6232_ready)
		return -1;

	/* enable the wake sources so a key press can pull the INT line
	 * low in S2; the pwrkey interrupt bits are unmasked by
	 * pm_rail_int_mask_suspend()
	 */
	ip6232_update_bits(IP6232_REG_PMU_CTL0, IP6232_PWRKEY_WK_EN,
			   IP6232_PWRKEY_WK_EN);

	/* drop stale pending flags (e.g. from the power-on press) */
	return ip6232_write(IP6232_REG_PWRONOFF_PENDING,
			    IP6232_PWRKEY_INT_FLAGS);
}

/*
 * Put every BUCK/LDO into ECO (light load, low Iq) mode, or back to
 * normal mode. ECO reduces the PMIC quiescent current while the SoC
 * sleeps; normal mode is restored on resume for load transients.
 */
void pm_rail_set_eco(int on)
{
	int r;

	if (!ip6232_ready)
		return;

	/* DCDC_MODE_SEL0~5: MODE bit per channel, bit2 = odd, bit5 = even */
	for (r = 0; r < 6; r++)
		ip6232_update_bits(IP6232_REG_DCDC_MODE_SEL(1) + r,
				   IP6232_DCDC_MODE_MASK,
				   on ? IP6232_DCDC_MODE_MASK : 0);

	/* LDO_MODE_SEL0: LDO1~8 one bit each; SEL1: LDO9~11 in bit0~2 */
	ip6232_update_bits(IP6232_REG_LDO_MODE_SEL0, 0xff, on ? 0xff : 0);
	ip6232_update_bits(IP6232_REG_LDO_MODE_SEL1, 0x07, on ? 0x07 : 0);

	printf("ip6232: rails %s ECO mode\n", on ? "enter" : "leave");
}

int pm_rail_pwrkey_pending(void)
{
	uint8_t pending = 0;
	int ret;

	if (!ip6232_ready)
		return -1;

	ret = ip6232_read(IP6232_REG_PWRONOFF_PENDING, &pending);
	if (ret < 0)
		return ret;

	if (pending)
		ip6232_write(IP6232_REG_PWRONOFF_PENDING, pending);

	return pending;
}
