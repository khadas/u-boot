/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_portable_ext.h"

#include <FreeRTOS.h>

#include "arm-smccc.h"
#include "common.h"
#include "gic.h"
#include "rtosinfo.h"
#include "task.h"

#define portMAX_IRQ_NUM 1024

static unsigned char irq_mask[portMAX_IRQ_NUM / 8];

/*-----------------------------------------------------------*/
static void pvPortSetIrqMask(uint32_t irq_num, int val)
{
	int idx, bit;
	unsigned long flags;

	portIRQ_SAVE(flags);
	bit = (irq_num & 0x7);
	idx = (irq_num / 8);
	if (val)
		irq_mask[idx] |= (1 << bit);
	else
		irq_mask[idx] &= ~(1 << bit);
	portIRQ_RESTORE(flags);
}

/*-----------------------------------------------------------*/
void vPortAddIrq(uint32_t irq_num)
{
	if (irq_num >= portMAX_IRQ_NUM)
		return;
	pvPortSetIrqMask(irq_num, 1);
}

/*-----------------------------------------------------------*/
void vPortRemoveIrq(uint32_t irq_num)
{
	if (irq_num >= portMAX_IRQ_NUM)
		return;
	pvPortSetIrqMask(irq_num, 0);
}

/*-----------------------------------------------------------*/
void vPortReleaseAllIrq(void)
{
	uint32_t irq = 0, i;

	portDISABLE_INTERRUPTS();

	for (irq = 0; irq < portMAX_IRQ_NUM; irq += 8) {
		for (i = 0; i < 8; i++) {
			/*
			 * The coverity tool detects a defect if the range of (irq+i) isn't checked,
			 * it may lead to Out-of-bounds access.
			 * However, the function plat_gic_irq_unregister will check it use assert,
			 * so this defect can be ignored.
			 */
			/* coverity[338974:SUPPRESS] */
			if ((irq_mask[irq / 8] & (1 << i)))
				plat_gic_irq_unregister(irq + i);
		}
	}
}

/*-----------------------------------------------------------*/
unsigned int xPortIsIsrContext(void)
{
#if CONFIG_ARM64
	return ullPortInterruptNesting == 0 ? 0 : 1;
#else
	return ulPortInterruptNesting == 0 ? 0 : 1;
#endif
}
