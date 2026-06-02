/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"

/* Ensure CONFIG_DMALLOC_SIZE is defined externally or in config, e.g., #define CONFIG_DMALLOC_SIZE 32 */

struct MemLeak
{
	uint8_t isUsed;		  /* Slot status: 1 - in use, 0 - free */
	size_t TaskNum;		  /* Slot ID for display purpose */
	size_t WantSize;	  /* Size of the last allocation */
	size_t FreeSize;	  /* Size of the last free */
	size_t WantTotalSize; /* Cumulative allocated total size */
	size_t FreeTotalSize; /* Cumulative freed total size */
	size_t MallocCount;	  /* Total allocation count */
	size_t FreeCount;	  /* Total free count */
	TaskHandle_t xOwner;  /* Direct task handle matching */
};

struct MemLeak MemLeak_t[CONFIG_DMALLOC_SIZE];

/**
 * @brief Get or allocate a free slot by matching the task handle directly
 */
static int prvGetOrAssignTaskSlot(TaskHandle_t xTask)
{
	if (xTask == NULL)
		return 0; // Default to slot 0 before the scheduler starts

	// 1. Search existing slots using the task handle directly
	for (int i = 1; i < CONFIG_DMALLOC_SIZE; i++)
	{
		if (MemLeak_t[i].isUsed && MemLeak_t[i].xOwner == xTask)
		{
			return i;
		}
	}

	// 2. If not found, find a free slot
	int assignedSlot = -1;
	for (int i = 1; i < CONFIG_DMALLOC_SIZE; i++)
	{
		if (!MemLeak_t[i].isUsed)
		{
			memset(&MemLeak_t[i], 0, sizeof(struct MemLeak));
			MemLeak_t[i].isUsed = 1;
			MemLeak_t[i].TaskNum = i;
			MemLeak_t[i].xOwner = xTask;
			assignedSlot = i;
			break;
		}
	}

	return assignedSlot;
}

/**
 * @brief Record memory allocation
 */
void vdRecordMalloc(size_t xWantedSize)
{
	if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED)
	{
		MemLeak_t[0].WantSize = xWantedSize;
		MemLeak_t[0].WantTotalSize += xWantedSize;
		MemLeak_t[0].MallocCount++;
		return;
	}

	int idx = prvGetOrAssignTaskSlot(xTaskGetCurrentTaskHandle());
	if (idx > 0 && idx < CONFIG_DMALLOC_SIZE)
	{
		MemLeak_t[idx].WantSize = xWantedSize;
		MemLeak_t[idx].WantTotalSize += xWantedSize;
		MemLeak_t[idx].MallocCount++;
	}
}

/**
 * @brief Record memory release
 */
void vdRecordFree(size_t xFreeSize)
{
	if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED)
	{
		MemLeak_t[0].FreeSize = xFreeSize;
		MemLeak_t[0].FreeTotalSize += xFreeSize;
		MemLeak_t[0].FreeCount++;
		return;
	}

	int idx = prvGetOrAssignTaskSlot(xTaskGetCurrentTaskHandle());
	if (idx > 0 && idx < CONFIG_DMALLOC_SIZE)
	{
		MemLeak_t[idx].FreeSize = xFreeSize;
		MemLeak_t[idx].FreeTotalSize += xFreeSize;
		MemLeak_t[idx].FreeCount++;
	}
}

/**
 * @brief Hook handler when a task is deleted: match handle, merge data, and free the slot
 */
void xClearSpecDmallocNode(void *xTask)
{
	if (xTask == NULL)
	{
		return;
	}

	for (int i = 1; i < CONFIG_DMALLOC_SIZE; i++)
	{
		if (MemLeak_t[i].isUsed && MemLeak_t[i].xOwner == xTask)
		{
			MemLeak_t[0].WantTotalSize += MemLeak_t[i].WantTotalSize;
			MemLeak_t[0].FreeTotalSize += MemLeak_t[i].FreeTotalSize;
			MemLeak_t[0].MallocCount += MemLeak_t[i].MallocCount;
			MemLeak_t[0].FreeCount += MemLeak_t[i].FreeCount;

			memset(&MemLeak_t[i], 0, sizeof(struct MemLeak));
			break;
		}
	}
}

/**
 * @brief Print Dmalloc statistics using slot ID (tid).
 *        Pass 0 to print all active tasks and global slot, or pass a specific slot ID to query.
 */
int vPrintDmallocInfo(int tid)
{
	printf("Taskname    \tId\tLastmalloc\tLastfree\tTotalmalloc\tTotalfree\tMcount\tFcount\n");

	taskENTER_CRITICAL();
	for (int i = 0; i < CONFIG_DMALLOC_SIZE; i++)
	{
		if (i != 0 && !MemLeak_t[i].isUsed)
			continue;

		// If a specific slot ID is provided, filter out other slots
		if (tid != 0 && i != tid)
			continue;

		const char *name = (i == 0) ? "[Global/Sys]" : pcTaskGetName(MemLeak_t[i].xOwner);

		printf("%-12s\t%-4lu\t%-10lu\t%-8lu\t%-11lu\t%-9lu\t%-6lu\t%lu\n",
			   name,
			   (unsigned long)MemLeak_t[i].TaskNum,
			   (unsigned long)MemLeak_t[i].WantSize,
			   (unsigned long)MemLeak_t[i].FreeSize,
			   (unsigned long)MemLeak_t[i].WantTotalSize,
			   (unsigned long)MemLeak_t[i].FreeTotalSize,
			   (unsigned long)MemLeak_t[i].MallocCount,
			   (unsigned long)MemLeak_t[i].FreeCount);
	}
	taskEXIT_CRITICAL();

	return 0;
}