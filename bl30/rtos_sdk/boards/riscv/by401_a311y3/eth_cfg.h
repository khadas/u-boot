/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __ETH_CFG_H_
#define __ETH_CFG_H_

#include <gpio.h>

#define ETH_RESET_GPIO_NUM		GPIOZ_15
#define ETH_RESET_ACTIVE_LEVEL		GPIO_LEVEL_LOW
#define ETH_RESET_GPIO_IS_OD_PIN

#define ETH_WAKEUP_GPIO_NUM		GPIOZ_14
#define ETH_WAKEUP_EDGE			IRQF_TRIGGER_FALLING

#endif /* __ETH_CFG_H_ */

