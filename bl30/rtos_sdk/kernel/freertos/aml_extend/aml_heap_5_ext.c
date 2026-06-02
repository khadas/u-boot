/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_heap_5_ext.h"
#include <stdio.h>

int vPrintFreeListAfterMallocFail(void)
{
	BlockLink_t *pxIterator;
	int total_free_size = 0;

	/*
	 * The pxIterator.pxNextFreeBlock is never NULL.
	 */
	/* coverity[dereference] */
	for (pxIterator = &xStart; pxIterator != pxEnd; pxIterator = pxIterator->pxNextFreeBlock)
	{
		printf("the address: %p, len: %d\n", pxIterator, (int)(pxIterator->xBlockSize));
		total_free_size += (pxIterator->xBlockSize);
	}
	printf("the total free size: %d\n", total_free_size);

	return 0;
}

void *pvPortRealloc(void *ptr, size_t size)
{
	void *p = NULL;
	size_t old_len = 0;
	size_t len = 0;

	if (ptr)
	{
		BlockLink_t *pxTmp = (BlockLink_t *)(((uint8_t *)ptr) - xHeapStructSize);
		old_len = pxTmp->xBlockSize - xHeapStructSize;
		len = old_len < size ? old_len : size;
		if (!size)
		{
			vPortFree(ptr);
			return NULL;
		}

		p = pvPortMalloc(size);
		if (p)
		{
			memcpy(p, ptr, len);
			if (size > len)
				memset((char *)p + len, 0, size - len);
		}
		vPortFree(ptr);
	}
	else
	{
		p = pvPortMalloc(size);
	}

	return p;
}

#if CONFIG_LIBC_STD_MEMALIGN
uint32_t is_memalign_ptr(void *ptr)
{
#define heapBLOCK_IS_ALLOCATED( pxBlock )	( ( ( pxBlock->xBlockSize ) & xBlockAllocatedBit ) != 0 )

	uint8_t *puc = NULL;
	uint8_t *puc_pre = NULL;
	BlockLink_t *pxLink;
	BlockLink_t *pre_pxLink;

	/* the condition guarantee the ptr is not less than zero by puc and puc_pre */
	if ((uintptr_t)ptr >= (sizeof(void *) + (xHeapStructSize << 1))) {
		puc = (uint8_t *)ptr;
		puc -= xHeapStructSize;
		puc_pre = ((void **)ptr)[-1];
		puc_pre -= xHeapStructSize;
		pxLink = (void *)puc;
		pre_pxLink = (void *)puc_pre;
		if (( heapBLOCK_IS_ALLOCATED(pxLink) == 0 ) && ( heapBLOCK_IS_ALLOCATED( pre_pxLink ) != 0 ))
			return 1;
		else
			return 0;
	}

	return 0;
}
#endif
