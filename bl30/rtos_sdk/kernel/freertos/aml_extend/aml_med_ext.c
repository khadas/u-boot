/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */
#include "printk.h"
#include "common.h"
#ifdef CONFIG_MEMORY_ERROR_DETECTION_BACKTRACE
#include "stack_trace.h"
#endif

#define UNWIND_DEPTH 5
#define RAM_REGION_NUMS 2

#define HEAD_CANARY(x) (*(size_t *)(((size_t)(x) + xHeapStructSize) - sizeof(size_t)))
#define TAIL_CANARY(x, y) (*(size_t *)((\
		((size_t)(x) + (size_t)(y) + xHeapStructSize + sizeof(size_t) - 1) \
		& (~(sizeof(size_t) - 1)))))

#define HEAD_CANARY_PATTERN ((size_t)( \
	sizeof(size_t) == 4 ? 0x54555657U : \
	sizeof(size_t) == 8 ? 0x5051525354555657ULL : 0))

#define TAIL_CANARY_PATTERN ((size_t)( \
	sizeof(size_t) == 4 ? 0x64656667U : \
	sizeof(size_t) == 8 ? 0x6061626364656667ULL : 0))

#define ADDR_IS_LEGAL(x) ( \
	((size_t)(x) >= configTEXT_BASE) && \
	((size_t)(x) <  (configTEXT_BASE + configMEM_LEN)))

#define FREE_BLOCK_CANARY	0xAA

#ifdef CONFIG_MEMORY_ERROR_DETECTION_BENCHMARKS
#define DEBUG_PRINT(...)
#else
#ifdef CONFIG_XTENSA
#define DEBUG_PRINT(...) printf(__VA_ARGS__)
#else
#define DEBUG_PRINT(...) printk(__VA_ARGS__)
#endif
#endif

#define MED_ASSERT(x)							\
	do {										\
		if ((x) == 0) {							\
			med_assert_call(__FILE__, __LINE__);\
		}									\
	} while (0)

/* Used to define the bss and data segments in the program. */
struct tmemory_region {
	size_t *startAddress;
	size_t size;
};

/* Assignment Process Tracker */
struct alloc_trace_block {
	BlockLink_t *allocHandle;
	TaskHandle_t xOwner;
	size_t blockSize;
	size_t requestSize;
#ifdef CONFIG_MEMORY_ERROR_DETECTION_BACKTRACE
	unsigned long backTrace[UNWIND_DEPTH];
#endif
};

/* allocation buffer pool tracking alloc */
struct alloc_trace_block allocList[CONFIG_MEMORY_ERROR_DETECTION_SIZE];

#if defined(CONFIG_ARM64) || defined(CONFIG_ARM)
extern uint8_t _bss_start[];
extern uint8_t _bss_len[];
extern uint8_t _data_start[];
extern uint8_t _data_len[];
struct tmemory_region globalRam[RAM_REGION_NUMS] = {
	{(size_t *)_bss_start, (size_t)_bss_len}, {(size_t *)_data_start, (size_t)_data_len}};
#endif

//assert print
static void med_assert_call(const char *file, uint32_t line)
{
	DEBUG_PRINT("MEMORY ERROR DETECTION ASSERT!  Line %d of file %s\r\n", line, file);
#ifdef CONFIG_MEMORY_ERROR_DETECTION_BACKTRACE
	dump_stack();
#endif
	for (;;)
		;
}

/* For pinpointing the location of anomalies(dump stack) */
// print_traceitem
#ifdef CONFIG_MEMORY_ERROR_DETECTION_BACKTRACE
static void print_traceitem(unsigned long *trace)
{
	int i;
	DEBUG_PRINT("\tCallTrace:\n");
	for (i = 0; i < UNWIND_DEPTH; i++) {
		DEBUG_PRINT("\t");
#ifndef CONFIG_MEMORY_ERROR_DETECTION_BENCHMARKS
		print_symbol(*(trace + i));
#endif
	}
}
#endif

// get_calltrace
#ifdef CONFIG_MEMORY_ERROR_DETECTION_BACKTRACE
static void get_calltrace(unsigned long *trace)
{
#define CT_SKIP 2
	int32_t ret, i;
	unsigned long _trace[32];

	ret = get_backtrace(NULL, _trace, UNWIND_DEPTH + CT_SKIP);
	if (ret)
		for (i = 0; i < UNWIND_DEPTH; i++)
			trace[i] = _trace[i + CT_SKIP];
}
#endif

// On-site printing from memory
#ifdef CONFIG_MEMORY_ERROR_DETECTION_PRINT
static void print_memory_site_info(uint8_t *address, size_t offset)
{
#define STEP_VALUE_FOR_MEMORY 8

	int step;
	size_t loops;
	size_t align_addr;

	align_addr = (size_t)address + offset;
	align_addr = (align_addr + (sizeof(size_t) - 1)) & (~(sizeof(size_t) - 1));
	address = (uint8_t *)align_addr;

	DEBUG_PRINT("Out-of-bounds address dump information (ADDRESS:0x%08x)\n",
			(size_t)address);
	DEBUG_PRINT("\t ADDRESS -%d\n", STEP_VALUE_FOR_MEMORY * sizeof(size_t));

	for (step = (STEP_VALUE_FOR_MEMORY - 1); step >= 0; step--) {
		DEBUG_PRINT("\t");
		for (loops = sizeof(size_t); loops > 0; loops--)
			DEBUG_PRINT("%02x ", *(address - loops - step * sizeof(size_t)));
		DEBUG_PRINT("\n");
	}

	DEBUG_PRINT("\t ADDRESS\n");

	for (step = 0; step < STEP_VALUE_FOR_MEMORY; step++) {
		DEBUG_PRINT("\t");
		for (loops = 0; loops < sizeof(size_t); loops++)
			DEBUG_PRINT("%02x ", *(address + loops + step * sizeof(size_t)));
		DEBUG_PRINT("\n");
	}
}
#endif

/* Additional functions to scan memory (buffer overflow, memory leaks) */
// vPortUpdateFreeBlockList
static void vPortUpdateFreeBlockList(void)
{
	BlockLink_t *start = xStart.pxNextFreeBlock;

	while (start != NULL && ADDR_IS_LEGAL(start)) {
		HEAD_CANARY(start) = HEAD_CANARY_PATTERN;
		start = start->pxNextFreeBlock;
	}
}

// Output out-of-bounds field information
static int xPrintOutOfBoundSite(size_t pos)
{
	int result = 0;
	TaskStatus_t status;

	/* Header integrity check */
	if (HEAD_CANARY(allocList[pos].allocHandle) != HEAD_CANARY_PATTERN) {
		DEBUG_PRINT("ERROR!!! detected buffer overflow(HEAD)\r\n");

		size_t buffer_address =
			(size_t)(allocList[pos].allocHandle) + xHeapStructSize;
		size_t buffer_size =
			allocList[pos].allocHandle->xBlockSize & ~xBlockAllocatedBit;

		if (allocList[pos].xOwner) {
			vTaskGetInfo(allocList[pos].xOwner, &status, 0, 0);
			DEBUG_PRINT(
				"\tTask owner:(%s) buffer address:(%x) request size:(%u) block size:(%u)\r\n",
				status.pcTaskName, buffer_address, allocList[pos].requestSize,
				buffer_size);
		} else {
			DEBUG_PRINT(
				"\tTask owner:(NULL) buffer address:(%x) request size:(%u) block size:(%u)\r\n",
				buffer_address, allocList[pos].requestSize, buffer_size);
		}
#ifdef CONFIG_MEMORY_ERROR_DETECTION_BACKTRACE
		print_traceitem(allocList[pos].backTrace);
#endif

#ifdef CONFIG_MEMORY_ERROR_DETECTION_PRINT
		print_memory_site_info((uint8_t *)buffer_address, 0);
#endif
		result++;
	}

	/* Tail integrity check */
	if (TAIL_CANARY(allocList[pos].allocHandle, allocList[pos].requestSize) !=
		TAIL_CANARY_PATTERN) {
		size_t buffer_address =
			(size_t)(allocList[pos].allocHandle) + xHeapStructSize;
		size_t buffer_size =
			allocList[pos].allocHandle->xBlockSize & ~xBlockAllocatedBit;

		DEBUG_PRINT("ERROR!!! detected buffer overflow(TAIL)\r\n");

		if (allocList[pos].xOwner) {
			vTaskGetInfo(allocList[pos].xOwner, &status, 0, 0);
			DEBUG_PRINT(
				"\tTask owner:(%s) buffer address:(%x) request size:(%u) block size:(%u)\r\n",
				status.pcTaskName, buffer_address, allocList[pos].requestSize,
				buffer_size);
		} else {
			DEBUG_PRINT(
				"\tTask owner:(NULL) buffer address:(%x) request size:(%u) block size:(%u)\r\n",
				buffer_address, allocList[pos].requestSize, buffer_size);
		}

#ifdef CONFIG_MEMORY_ERROR_DETECTION_BACKTRACE
		print_traceitem(allocList[pos].backTrace);
#endif

#ifdef CONFIG_MEMORY_ERROR_DETECTION_PRINT
		print_memory_site_info((uint8_t *)buffer_address, allocList[pos].requestSize);
#endif
		result++;
	}

	return result;
}

//Check for memory overflow in allocated memory blocks.
static int xPortValidateAllocatedMemory(void)
{
	int result = 0;
	size_t pos = 0;

	/* Iterate through the allocation tracking list */
	while (pos < CONFIG_MEMORY_ERROR_DETECTION_SIZE) {
		/* If the block is allocated, check for memory corruption */
		if (allocList[pos].allocHandle)
			result += xPrintOutOfBoundSite(pos);

		/* Move to the next entry in the allocation list */
		pos++;
	}

	return result;
}

// output memory leak scene
static void printMemoryLeakSite(size_t pos, size_t allocatedAddress)
{
	TaskStatus_t status;
	size_t buffer_size = allocList[pos].allocHandle->xBlockSize & ~xBlockAllocatedBit;

	DEBUG_PRINT("WARNING!!! detected buffer leak\r\n");

	if (allocList[pos].xOwner) {
		vTaskGetInfo(allocList[pos].xOwner, &status, 0, 0);
		DEBUG_PRINT(
			"\tTask owner:(%s) buffer address:(%x) request size:(%u) block size:(%u)\r\n",
			status.pcTaskName, allocatedAddress, allocList[pos].requestSize,
			buffer_size);
	} else {
		DEBUG_PRINT(
			"\tTask owner:(NULL) buffer address:(%x) request size:(%u) block size:(%u)\r\n",
			allocatedAddress, allocList[pos].requestSize, buffer_size);
	}

#ifdef CONFIG_MEMORY_ERROR_DETECTION_BACKTRACE
	print_traceitem(allocList[pos].backTrace);
#endif
}

// scan dynamic memory is leak?
static int xScanDynamicMemory(size_t pos, size_t allocatedAddress)
{
	size_t idx;
	size_t *eAdd, *sAdd;

	for (idx = 0; idx < CONFIG_MEMORY_ERROR_DETECTION_SIZE; idx++) {
		if ((pos != idx) && (allocList[idx].allocHandle)) {
			/* Calculate the current thread stack address range */
			sAdd = (size_t *)(xHeapStructSize +
					  (size_t)(allocList[idx].allocHandle));
			eAdd = (size_t *)(allocList[idx].requestSize + (size_t)sAdd);
			/* scan the current memory block */
			for (; sAdd < eAdd; sAdd++) {
				if (*sAdd == allocatedAddress)
					return 1;
			}
		}
	}
	return 0;
}

// Scan static memory blocks
#ifdef CONFIG_MEMORY_ERROR_DETECTION_STATIC_SUPPORT
static int xScanStaticMemory(size_t allocatedAddress)
{
	int i;
	size_t *eAdd, *sAdd;
	size_t *jumpSAdd = (size_t *)(&allocList[0]);
	size_t *jumpEAdd = (size_t *)((size_t)jumpSAdd + sizeof(allocList));

	for (i = 0; i < RAM_REGION_NUMS; i++) {
		/* Calculate the address range of the static memory area */
		sAdd = globalRam[i].startAddress;
		eAdd = (size_t *)((size_t)(sAdd) + globalRam[i].size);
		/* scan bss & data segment */
		for (; sAdd < eAdd; sAdd++) {
			if ((*sAdd == allocatedAddress) &&
				((sAdd < jumpSAdd) || (sAdd > jumpEAdd)))
				return 1;
		}
	}
	return 0;
}
#endif
/****************************************************************/
// vPortAddToList
static void vPortAddToList(size_t pointer, size_t tureSize)
{
	size_t pos = 0;
	BlockLink_t *temp = (BlockLink_t *)pointer;

	HEAD_CANARY(temp) = HEAD_CANARY_PATTERN;
	TAIL_CANARY(temp, tureSize) = TAIL_CANARY_PATTERN;
	/* Fill Tracking Info Block */
	while (pos < CONFIG_MEMORY_ERROR_DETECTION_SIZE) {
		if (!allocList[pos].allocHandle) {
			allocList[pos].requestSize = tureSize;
			/* cache block size */
			allocList[pos].blockSize = temp->xBlockSize;
			/* mount malloc point */
			allocList[pos].allocHandle = (BlockLink_t *)pointer;
			/* get call stack info */
#ifdef CONFIG_MEMORY_ERROR_DETECTION_BACKTRACE
			get_calltrace(allocList[pos].backTrace);
#endif
			/* Current task owener */
			if (xTaskGetCurrentTaskHandle() &&
				xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
				allocList[pos].xOwner = xTaskGetCurrentTaskHandle();
			} else {
				allocList[pos].xOwner = NULL;
			}
			break;
		}
		/* increment */
		pos++;
	}
}

// vPortRmFromList
static void vPortRmFromList(size_t pointer)
{
	size_t pos;
	/* The allocated address of the current block */
	size_t allocatedAddress = xHeapStructSize + pointer;
	/* Check if the task is freed */
	for (pos = 0; pos < CONFIG_MEMORY_ERROR_DETECTION_SIZE; pos++) {
		if (((size_t)(allocList[pos].xOwner)) == allocatedAddress)
			allocList[pos].xOwner = NULL;
	}
	/* Release the specified tracking block */
	for (pos = 0; pos < CONFIG_MEMORY_ERROR_DETECTION_SIZE; pos++) {
		if (allocList[pos].allocHandle == (BlockLink_t *)pointer) {
			allocList[pos].xOwner = NULL;
			allocList[pos].blockSize = 0;
			allocList[pos].requestSize = 0;
			allocList[pos].allocHandle = NULL;
#ifdef CONFIG_MEMORY_ERROR_DETECTION_BACKTRACE
			memset(allocList[pos].backTrace, 0, sizeof(allocList[pos].backTrace));
#endif
			break;
		}
	}
}

/**
 * @brief Fill the header of a block being merged with a canary pattern.
 *
 * This function is called during the merging of adjacent free blocks.
 * When a free block is merged into another, its own header (BlockLink_t)
 * becomes obsolete and will no longer be used.
 *
 * To detect potential use-after-free or corruption in this invalidated memory,
 * we treat the header as regular freed memory and fill it with the FREE_BLOCK_CANARY pattern.
 *
 * @param pxBlock Pointer to the block whose header is to be poisoned.
 */
static void vFillFreedBlockHeaderWithCanary(BlockLink_t *pxBlock)
{
#ifdef CONFIG_MEMORY_ERROR_DETECTION_FREE_BLOCK
	size_t headerAddr = (size_t)pxBlock;
	// DEBUG_PRINT("hhh set addr :%lx size:%x\n", headerAddr, xHeapStructSize);
	// Fill the obsolete header memory with canary pattern.
	memset((void *)headerAddr, FREE_BLOCK_CANARY, xHeapStructSize);
#else
	UNUSED_PARAM(pxBlock);
#endif
}

/**
 * @brief Fill the payload (body) of a freed memory block with a canary pattern.
 *
 * This function is used after a memory block is freed and before it is inserted
 * into the free list. It helps detect use-after-free bugs by poisoning the entire
 * usable memory area (excluding the block header) with a known pattern.
 *
 * The memory range is checked for validity before writing.
 *
 * @param pxBlock Pointer to the block whose body is to be filled.
 */
static void vFillFreedBlockBodyWithCanary(BlockLink_t *pxBlock)
{
	// DEBUG_PRINT("zzz start pxBlock:%p size:%lx\n", pxBlock, pxBlock->xBlockSize);
#ifdef CONFIG_MEMORY_ERROR_DETECTION_FREE_BLOCK
	size_t payloadAddr = (size_t)pxBlock + xHeapStructSize;
	size_t payloadSize = pxBlock->xBlockSize - xHeapStructSize;

	if (ADDR_IS_LEGAL(payloadAddr) && ADDR_IS_LEGAL(payloadAddr + payloadSize)) {
		// Fill the payload region with canary pattern to detect future invalid access.
		memset((void *)payloadAddr, FREE_BLOCK_CANARY, payloadSize);
#ifdef CONFIG_MEMORY_ERROR_DETECTION_FREE_BLOCK_ENHANCE
		MED_ASSERT(xPortValidateAllocatedMemory() == 0);
#endif
	} else {
		DEBUG_PRINT("Warning: Free block is corrupted at %p size: 0x%x\n",
					pxBlock, pxBlock->xBlockSize);
		MED_ASSERT(0);  // Trigger failure to prevent further corruption.
	}
#else
	UNUSED_PARAM(pxBlock);
#endif
}

#ifdef CONFIG_MEMORY_ERROR_DETECTION_FREE_BLOCK
// Print the used (allocated) blocks that are adjacent to the given free block.
static void vPrintAdjacentUsedBlocks(BlockLink_t *freeBlock)
{
	int i;
	volatile size_t allocStart, allocEnd;
	size_t freeStart = (size_t)freeBlock;
	size_t freeEnd = freeStart + freeBlock->xBlockSize;

	for (i = 0; i < CONFIG_MEMORY_ERROR_DETECTION_SIZE; i++) {
		if (allocList[i].allocHandle != NULL) {
			allocStart = (size_t)allocList[i].allocHandle;
			allocEnd = allocStart + (allocList[i].blockSize & (~xBlockAllocatedBit));
			if (freeStart == allocEnd) {
				DEBUG_PRINT("Prev used block: %p, size: 0x%x, requested: %d\n",
					allocList[i].allocHandle, allocList[i].blockSize,
					allocList[i].requestSize);
			}

			if (freeEnd == allocStart) {
				DEBUG_PRINT("Next used block: %p, size: 0x%x, requested: %d\n",
					allocList[i].allocHandle, allocList[i].blockSize,
					allocList[i].requestSize);
			}
		}
	}
}
//mem read32 0x401600 128

// Check integrity of the free memory blocks and detect use-after-free issues
static void vCheckFreeBlockIntegrity(void)
{
	BlockLink_t *freeBlock = &xStart;

	while ((freeBlock != NULL) && (freeBlock != pxEnd) && ADDR_IS_LEGAL(freeBlock)) {
		// Skip pxEnd sentinel block (not a real free block)
		if (freeBlock->xBlockSize != 0 &&
			((size_t)freeBlock + freeBlock->xBlockSize) != (size_t)pxEnd) {

			size_t freeAddr = (size_t)freeBlock + xHeapStructSize;
			size_t freeSize = freeBlock->xBlockSize - xHeapStructSize;
			volatile uint8_t *data = (volatile uint8_t *)freeAddr;

			for (size_t i = 0; i < freeSize; ++i) {
				if (data[i] != FREE_BLOCK_CANARY) {
					DEBUG_PRINT("\n>>> USE AFTER FREE DETECTED <<<\n");
					DEBUG_PRINT("Free Block : %p | Size : 0x%x\n",
						freeBlock, (unsigned int)freeBlock->xBlockSize);
					vPrintAdjacentUsedBlocks(freeBlock);
					MED_ASSERT(0);
				}
			}

			if (HEAD_CANARY(freeBlock) != HEAD_CANARY_PATTERN) {
				DEBUG_PRINT("\n>>> USE AFTER FREE DETECTED <<<\n");
				DEBUG_PRINT("Free Block : %p | Size : 0x%x\n",
					freeBlock, (unsigned int)freeBlock->xBlockSize);
				vPrintAdjacentUsedBlocks(freeBlock);
				MED_ASSERT(0);
			}
		}

		freeBlock = freeBlock->pxNextFreeBlock;
	}

	// If the free list was corrupted (i.e., did not terminate at pxEnd)
	if (freeBlock != pxEnd) {
		DEBUG_PRINT("\n>>> FREE LIST CORRUPTION DETECTED <<<\n");
		DEBUG_PRINT("Expected end at pxEnd = %p but chain terminated early\n", pxEnd);
		DEBUG_PRINT("======= Free List Dump =======\n");

		freeBlock = &xStart;
		while ((freeBlock != NULL) && ADDR_IS_LEGAL(freeBlock)) {
			DEBUG_PRINT("Block: %p | Size: 0x%08x\n",
						freeBlock, (unsigned int)freeBlock->xBlockSize);
			freeBlock = freeBlock->pxNextFreeBlock;
		}

		DEBUG_PRINT("========= End of Free List =========\n");
		MED_ASSERT(0);
	}
}
#endif
/****************************************************************/
// Check memory node for overflow?
int xCheckMallocNodeIsOver(void *node, size_t size)
{
#if defined(CONFIG_ARM64) || defined(CONFIG_ARM)
	unsigned long flags;
#endif
	size_t pos = 0, ret = 0;
	BlockLink_t *allocHandle = NULL;

#if defined(CONFIG_ARM64) || defined(CONFIG_ARM)
	portIRQ_SAVE(flags);
#else
	vTaskSuspendAll();
#endif

	/* get node handle */
	allocHandle = (BlockLink_t *)((size_t)(node)-xHeapStructSize);

	/* Single node fast detection */
	if ((HEAD_CANARY(allocHandle) != HEAD_CANARY_PATTERN) ||
		(TAIL_CANARY(allocHandle, size) != TAIL_CANARY_PATTERN)) {
		/* Find node buffer pool */
		while (pos < CONFIG_MEMORY_ERROR_DETECTION_SIZE) {
			if (allocList[pos].allocHandle == allocHandle)
				break;
			pos++;
		}

		/* Output out-of-bounds site */
		if (pos < CONFIG_MEMORY_ERROR_DETECTION_SIZE)
			xPrintOutOfBoundSite(pos);
		else
			DEBUG_PRINT("Out-of-bounds access\n");
		ret = 1;
	}

#if defined(CONFIG_ARM64) || defined(CONFIG_ARM)
	portIRQ_RESTORE(flags);
#else
	xTaskResumeAll();
#endif

	return ret;
}

// Check for out of bounds memory
int xPortCheckIntegrity(void)
{
	int result = 0;

	/* Scan free memory list integrity */
	BlockLink_t *start = xStart.pxNextFreeBlock;

	vTaskSuspendAll();

	/* Scan allocated memory integrity */
	result = xPortValidateAllocatedMemory();

	/* Integrity check of free block */
#ifndef CONFIG_MEMORY_ERROR_DETECTION_FREE_BLOCK
	do {
		MED_ASSERT(HEAD_CANARY(start) == HEAD_CANARY_PATTERN);
		start = start->pxNextFreeBlock;
	} while (start->pxNextFreeBlock != NULL);
#else
	vCheckFreeBlockIntegrity();
#endif

	MED_ASSERT(result == 0);

	xTaskResumeAll();

	return result;
}

// Check for orphaned memory(memleak detection)
int xPortMemoryScan(void)
{
	int result = 0;
	size_t found, allocatedAddress, pos;

	/* memory leak scan */
	for (pos = 0; pos < CONFIG_MEMORY_ERROR_DETECTION_SIZE; pos++) {
		/* Scan the specified memory mount point */
		if (allocList[pos].allocHandle) {
			/* update found mark */
			found = 0;
			/* Set target address */
			allocatedAddress = (size_t)(allocList[pos].allocHandle);
			allocatedAddress += xHeapStructSize;
			/* Scan all dynamic memory -1 */
			found = xScanDynamicMemory(pos, allocatedAddress);

			/* Scan all static memory -2 */
#ifdef CONFIG_MEMORY_ERROR_DETECTION_STATIC_SUPPORT
			if (!found)
				found = xScanStaticMemory(allocatedAddress);
#endif

			/* Didn't found any references to a pointer -3 */
			if (!found) {
				printMemoryLeakSite(pos, allocatedAddress);
				result++;
			}
		}
	}

	return result;
}
/************************* MED Benchmarks **************************/
#ifdef CONFIG_MEMORY_ERROR_DETECTION_BENCHMARKS

char *tempPool[CONFIG_MEMORY_ERROR_DETECTION_SIZE];
// med_benchmarks
void med_benchmarks(uint32_t nodeNums)
{
	size_t pos;
	int mallocNums = 0, idx = 0;
	uint64_t volatile timeBase = 0, runTime = 0;
	char *pbuf = NULL;
	size_t tBuf[10];

	configASSERT(nodeNums < CONFIG_MEMORY_ERROR_DETECTION_SIZE);

	/* Calculate the current active node */
	for (pos = 0; pos < CONFIG_MEMORY_ERROR_DETECTION_SIZE; pos++) {
		if (allocList[pos].allocHandle != NULL)
			mallocNums++;
	}

	printk("The benchmark node number is:%d current node:%d\r\n", nodeNums,
			mallocNums);

	/* Check if a node is outside the observation range */
	configASSERT(mallocNums <= nodeNums);

	/* Adjust the number of tracking nodes */
	while (mallocNums < nodeNums) {
		tempPool[idx] = pvPortMalloc(10);
		idx++;
		mallocNums++;
	}

	printk("<-------- MED TOOLS BENCHMARKS RESULT ---------->\r\n");

	memset(tBuf, 0, sizeof(tBuf));

	timeBase = xHwClockSourceRead();
	pbuf = malloc(0x100000);
	runTime = xHwClockSourceRead() - timeBase;
	printk("malloc 1MB took:(%d)(us) trace nodes:(%d)\r\n", runTime,
			mallocNums);

	timeBase = xHwClockSourceRead();
	free(pbuf);
	runTime = xHwClockSourceRead() - timeBase;
	printk("free   1MB took:(%d)(us) trace nodes:(%d)\r\n", runTime,
			mallocNums);

	/* vPortAddToList time consuming calculation */
	timeBase = xHwClockSourceRead();
	vPortAddToList((size_t)(&tBuf[5]), 5);
	runTime = xHwClockSourceRead() - timeBase;
	printk("The malloc additional time:(%d)(us) trace nodes:(%d)\r\n", runTime,
			mallocNums);

	/* vPortRmFromList time consuming calculation */
	pbuf = malloc(0x100000);
	timeBase = xHwClockSourceRead();
	vPortRmFromList((size_t)(&tBuf[5]));
#ifdef CONFIG_MEMORY_ERROR_DETECTION_FREE_BLOCK
	memset((void *)pbuf, FREE_BLOCK_CANARY, 0x100000);
#endif
	runTime = xHwClockSourceRead() - timeBase;
	free(pbuf);
	printk("The free additional time:(%d)(us) trace nodes:(%d)\r\n", runTime,
			mallocNums);

	/* xCheckMallocNodeIsOver time consuming calculation */
	timeBase = xHwClockSourceRead();
	xCheckMallocNodeIsOver(tempPool[0], 10);
	runTime = xHwClockSourceRead() - timeBase;
	printk("The single node out-of-bounds detection time:(%d)(us) trace nodes:(%d)\r\n",
			runTime, mallocNums);

	/* xPortCheckIntegrity time consuming calculation */
	timeBase = xHwClockSourceRead();
	xPortCheckIntegrity();
	runTime = xHwClockSourceRead() - timeBase;
	printk("The out-of-bounds detection time:(%d)(us) trace nodes:(%d)\r\n",
			runTime, mallocNums);

	/* xPortMemoryScan time consuming calculation */
	timeBase = xHwClockSourceRead();
	xPortMemoryScan();
	runTime = xHwClockSourceRead() - timeBase;
	printk("The leak detection time:(%d)(us) trace nodes:(%d)\r\n", runTime,
			mallocNums);

	/* free resources */
	while (idx) {
		idx--;
		vPortFree(tempPool[idx]);
	}
}

#endif
