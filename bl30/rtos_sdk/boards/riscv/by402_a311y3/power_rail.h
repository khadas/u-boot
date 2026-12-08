/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

/*
 * by401_a311y3 power rail abstraction.
 *
 * power.c drives a fixed set of semantic rails through a fixed call
 * sequence; the transport behind them lives in power_rail.c and is
 * IP6232-over-I2C on this board. Boards moving to the same PMIC copy
 * power_rail.[ch] and adjust the rail map / i2c pins only; power.c
 * stays untouched.
 */

#ifndef __POWER_RAIL_H__
#define __POWER_RAIL_H__

/*
 * Semantic rail ids, transport independent — pure software handles
 * mapped to IP6232 channels through rail_map[] in power_rail.c.
 * Core rails first, then the LDO-backed rails named after the
 * schematic net they feed.
 */
enum aml_rail {
	RAIL_VDDCPU_A55,
	RAIL_VDDCPU_A78,
	RAIL_VDDEE,		/* parallel pair controlled via the master */
	RAIL_VDDGPU,
	RAIL_VDDDDR,
	RAIL_VDDGPU_SRAM,	/* LDO2, VDD_GPU_SRAM */
	RAIL_VDDCPU_A78_SRAM,	/* LDO3, VDD_A78_SRAM */
	RAIL_VDDCPU_A55_SRAM,	/* LDO4, VDD_A55_SRAM */
	RAIL_VDDIO_Z,		/* LDO10, VDDIO_Z */
	RAIL_MAX
};

/*
 * Re-run on every STR pass: the first call initialises the i2c
 * transport and probes the PMIC, later calls only re-assert the i2c
 * pinmux (the S3 sequencer may reset it).
 */
void pm_rail_init(void);

/* set rail voltage in mV */
int pm_rail_set_voltage(enum aml_rail rail, int mv);

/* read back rail voltage in mV */
int pm_rail_get_voltage(enum aml_rail rail, int *mv);

/* rail power on: restore the normal voltage then enable */
int pm_rail_on(enum aml_rail rail);

/* rail power off: disable */
int pm_rail_off(enum aml_rail rail);

/* dump the raw PMIC registers behind every rail */
void pm_rail_dump_regs(void);

/*
 * Real shutdown: cut all rails (POFF strobe). Boards that cannot cut
 * power leave this as a no-op.
 */
void pm_rail_power_off(void);

/*
 * Back up every PMIC interrupt mask register and mask all interrupt
 * groups except the power key short/long press bits, so the shared
 * INT line can only report a key press while suspended. Must be
 * called after pm_rail_init() with the PMIC in S1.
 */
int pm_rail_int_mask_suspend(void);

/*
 * Restore the interrupt mask registers backed up by
 * pm_rail_int_mask_suspend() and clear the power key pending flags
 * accumulated while the PMIC was asleep.
 */
int pm_rail_int_mask_resume(void);

/*
 * Arm the IP6232 power key interrupt: enable the PWRKEY wake sources
 * and drop any stale pending flag so the INT line starts high.
 * pm_rail_init() and pm_rail_int_mask_suspend() must have been called
 * and the PMIC must be in S1.
 */
int pm_rail_pwrkey_irq_enable(void);

/*
 * Switch every BUCK/LDO between ECO (light load, low Iq) and normal
 * mode. ECO is applied right before the PMIC is put to sleep.
 */
void pm_rail_set_eco(int on);

/*
 * Read and clear (write-1-to-clear) the PWRONOFF pending flags.
 * Returns bit1 = short press, bit0 = long press, or <0 on error.
 * Only valid once the PMIC is back in S1 (SLEEP released).
 */
int pm_rail_pwrkey_pending(void);

#endif /* __POWER_RAIL_H__ */
