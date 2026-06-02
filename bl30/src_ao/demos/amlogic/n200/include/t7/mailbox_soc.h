/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __MAILBOX_H__
#define __MAILBOX_H__

#include "register.h"

/* MBOX CHANNEL ID */
#define AO2REE_CHANNEL   2
#define REE2AO_CHANNEL   3
#define TEE2AO_CHANNEL   5
#define DSPA2AO_CHANNEL  12
#define AO2DSPA_CHANNEL  13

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

/* DSPA to AOCPU driver ID */
#define DSPA2AO0         225

/* AOCPU to DSPA driver ID */
#define AO2DSPA0         233
#define AO2DSPA1         234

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

/* DSPA to AOCPU client ID */
#define DSPA2AO_DRV      DSPA2AO0

/* AOCPU to DSPA client ID */
#define AO2DSPA_CLK      AO2DSPA0

#define REV_VALID_CHANNEL(chan)     \
	configASSERT(chan == REE2AO_CHANNEL || chan == TEE2AO_CHANNEL	\
			|| chan == DSPA2AO_CHANNEL)

#define SEND_VALID_CHANNEL(chan)    \
	configASSERT(chan == AO2REE_CHANNEL || chan == AO2DSPA_CHANNEL)

#define TASK_PRIORITY (configMAX_PRIORITIES - 1)

#define IRQ_MAX 64
#define MAILBOX_AOCPU_IRQ 249 /* MBOX_IRQ1 */

#if (IRQ_MAX == 64)
    #define IRQ_REV_BIT(mbox)       ((uint64_t)1U << ((uint64_t)(mbox) * 2U))
    #define IRQ_SENDACK_BIT(mbox)   ((uint64_t)1U << ((uint64_t)(mbox) * 2U + 1U))
#else
    #define IRQ_REV_BIT(mbox)       ((uint32_t)1U << ((uint32_t)(mbox) * 2U))
    #define IRQ_SENDACK_BIT(mbox)   ((uint32_t)1U << ((uint32_t)(mbox) * 2U + 1U))
#endif

#define MAILBOX_IRQ_MASK  MAILBOX_IRQB_MASK0
#define MAILBOX_IRQ_MASK1 MAILBOX_IRQB_MASK1
#define MAILBOX_IRQ_CLR   MAILBOX_IRQB_CLR0
#define MAILBOX_IRQ_CLR1  MAILBOX_IRQB_CLR1
#define MAILBOX_IRQ_STS   MAILBOX_IRQB_STS0
#define MAILBOX_IRQ_STS1  MAILBOX_IRQB_STS1

#define IRQ_REV_NUM(mbox)     ((mbox)*2)
#define IRQ_SENDACK_NUM(mbox) ((mbox)*2 + 1)

#define IRQ_MASK  \
	(IRQ_REV_BIT(REE2AO_CHANNEL) | IRQ_REV_BIT(TEE2AO_CHANNEL) |   \
	 IRQ_REV_BIT(DSPA2AO_CHANNEL) | IRQ_SENDACK_BIT(AO2REE_CHANNEL) | \
	 IRQ_SENDACK_BIT(AO2DSPA_CHANNEL))

#endif
