/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __MAILBOX_SOC_H__
#define __MAILBOX_SOC_H__

#include "soc.h"
#include "register.h"

/* MBOX CHANNEL ID */
#define TEE2AO_CHANNEL    1
#define AO2REE_CHANNEL    2
#define REE2AO_CHANNEL    3

/* MBOX DRIVER ID */
/* AOCPU to ARMREE driver ID */
#define AO2REE0          0
#define AO2REE1          1
#define AO2REE2          2
#define AO2REE3          3
#define AO2REE4          4
#define AO2REE5          5
#define AO2REE6          6
#define AO2REE7          7
#define AO2REE8          8
#define AO2REE9          9
#define AO2REE10         10

/* ARMREE to AOCPU driver ID */
#define REE2AO0          64

/* ARMTEE to AOCPU driver ID */
#define TEE2AO0          128

/* MBOX CLIENT ID */
/* AOCPU to ARMREE client ID */
#define AO2REE_DEV       AO2REE0
#define AO2REE_VRTC      AO2REE1
#define AO2REE_RTC       AO2REE2
#define AO2REE_KEYPAD    AO2REE3
#define AO2REE_AOCEC     AO2REE4
#define AO2REE_LED       AO2REE5
#define AO2REE_ETH       AO2REE6
#define AO2REE_SPINLOCK  AO2REE7

/* ARMREE to AOCPU client ID */
#define REE2AO_DRV       REE2AO0

/* ARMTEE to AOCPU client ID */
#define TEE2AO_DRV       TEE2AO0

#define REV_VALID_CHANNEL(chan)     \
	configASSERT(chan == REE2AO_CHANNEL || chan == TEE2AO_CHANNEL)

#define SEND_VALID_CHANNEL(chan)    \
	configASSERT(chan == AO2REE_CHANNEL)

#define TASK_PRIORITY (configMAX_PRIORITIES - 1)

#define MAILBOX_AOCPU_REE_IRQ    87    //mbox_irq_to_receiver[3]
#define MAILBOX_AOCPU_REEACK_IRQ 82    //mbox_irq_to_sender[2]
#define MAILBOX_AOCPU_TEE_IRQ    85    //mbox_irq_to_receiver[1]
#define MAILBOX_AOCPU_TEEACK_IRQ 80    //mbox_irq_to_sender[0]

#define MAILBOX_AO2REE 0xFFFC7400
#define MAILBOX_REE2AO 0xFFFC7600
#define MAILBOX_AO2TEE 0xFFFC7A00
#define MAILBOX_TEE2AO 0xFFFC7800

#endif
