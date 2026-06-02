/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __ETH_CFG_H_
#define __ETH_CFG_H_

#include <gpio.h>

#define ETH_RESET_GPIO_NUM		GPIOH_9
#define ETH_RESET_ACTIVE_LEVEL		GPIO_LEVEL_LOW

#define ETH_WAKEUP_GPIO_NUM		GPIOH_10
#define ETH_WAKEUP_EDGE			IRQF_TRIGGER_FALLING

#endif /* __ETH_CFG_H_ */

