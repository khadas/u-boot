/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2026 Amlogic, Inc. All rights reserved.
 *
 * Amlogic u-boot pmic interface for injoinic ip6232
 */

#ifndef _AML_PMIC_H_
#define _AML_PMIC_H_

/* init pmic i2c device and select low page */
int ip6232_power_init(void);

/* get boot reason usb insert flag, 1 means pmic woke up from usb insert */
int ip6232_get_usb_boot(int *usb_boot);

#endif /* _AML_PMIC_H_ */
