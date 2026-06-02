/*
 * FreeRTOS Kernel V10.0.1
 * Copyright (C) 2017 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * http://www.FreeRTOS.org
 * http://aws.amazon.com/freertos
 *
 * 1 tab == 4 spaces!
 */

/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

/* Scheduler includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "portmacro.h"



#include <stdio.h>

#include "n200_func.h"
#include "soc.h"
#include "riscv_encoding.h"
#ifdef CONFIG_N200_REVA
//#include "riscv_encoding.h"
#include "n200_pic_tmr.h"
#else
#include "n200_eclic.h"
#endif
#include "n200_timer.h"
#include <riscv_bits.h>
#include "common.h"
#ifdef CONFIG_DEBUG_COREDUMP
#include "coredump.h"
#endif
#if (configUSE_TICKLESS_IDLE == 1)
#include "soc_business.h"
#endif

/* Standard Includes */
#include <stdlib.h>
#include <unistd.h>
//#include "printf.h"

/* Each task maintains its own interrupt status in the critical nesting
variable. */
UBaseType_t uxCriticalNesting = 0xaaaaaaaa;

#if USER_MODE_TASKS
	unsigned long MSTATUS_INIT = (MSTATUS_MPIE);
#else
	unsigned long MSTATUS_INIT = (MSTATUS_MPP | MSTATUS_MPIE);
#endif


/*
 * Used to catch tasks that attempt to return from their implementing function.
 */
static void prvTaskExitError( void );
unsigned long ulSynchTrap(unsigned long mcause, unsigned long sp, unsigned long arg1);
#ifdef CONFIG_N200_REVA
uint32_t vPortSysTickHandler(uint32_t int_num);
#else
void vPortSysTickHandler(void);
#endif
void vPortSetupTimer(void);
void vPortSetup(void);
void vPortSysTickHandler_soc(void);

/* System Call Trap */
unsigned long ulSynchTrap(unsigned long mcause, unsigned long sp, unsigned long arg1)
{
	int i = 0;
	uint32_t mstatus_mps_bits;
	char *exception_info = NULL;
	#ifdef CONFIG_N300
	unsigned long md_code = read_csr(mdcause) & 0x7;
	char *md_info = NULL;
	#endif

	switch (mcause&0X00000fff)	{
		//on User and Machine ECALL, handler the request
		case 8:
		case 11:
			if (arg1 == IRQ_DISABLE)	{
				//zero out mstatus.mpie
				clear_csr(mstatus,MSTATUS_MPIE);

			} else if(arg1 == IRQ_ENABLE)	{
				//set mstatus.mpie
				set_csr(mstatus,MSTATUS_MPIE);

			} else if(arg1 == PORT_YIELD)		{
				//always yield from machine mode
				unsigned long submode = read_csr_msubmode;
				if ((submode & 0x300) == 0x100)
					break;

				//fix up mepc on sync trap
				unsigned long epc = read_csr(mepc);
				vPortYield(sp,epc+4); //never returns

			} else if(arg1 == PORT_YIELD_TO_RA)	{

				vPortYield(sp,(*(unsigned long*)(sp+1*sizeof(sp)))); //never returns
			}

			break;
		default:
			#ifdef CONFIG_N300
			switch (mcause & 0x1f) {
			#else
			switch (mcause & 0xf) {
			#endif
			case 0:
				exception_info = "Instruction address misaligned";
				break;
			case 1:
				exception_info = "Instruction access fault";
				break;
			case 2:
				exception_info = "Illegal instruction";
				break;
			case 3:
				exception_info = "Breakpoint";
				break;
			case 4:
				exception_info = "Load address misaligned";
				break;
			case 5:
				exception_info = "Load access fault";
				break;
			case 6:
				exception_info = "Store/AMO address misaligned";
				break;
			case 7:
				exception_info = "Store/AMO access fault";
				break;
			#ifdef CONFIG_N300
			case 24:
				exception_info = "Stack Overflow";
				break;
			case 25:
				exception_info = "Stack Underflow";
				break;
			#endif
			default:
				exception_info = "not defined, pls check riscv guide";
				break;
			}

			mstatus_mps_bits = ((read_csr(mstatus) & 0x00000600) >> 9);
			printf("In trap handler\n");
			printf("msubmode: 0x%lx\n", read_csr_msubmode);
			printf("mstatus.MPS: 0x%x\n", mstatus_mps_bits);
			printf("mcause: %lx, exception info: %s\n", mcause, exception_info);
			#ifdef CONFIG_N300
			switch (md_code) {
			case 1:
				md_info = "pmp";
				break;
			case 2:
				md_info = "bus";
				break;
			case 3:
				md_info = "bus NICE";
				break;
			case 7:
				md_info = "ecc";
				break;
			default:
				md_info = "none";
				break;
			};
			printf("mdcause: %lx, md_info: %s\n", md_code, md_info);
			#endif
			printf("mepc: 0x%lx\n", read_csr(mepc));
			printf("mtval: 0x%lx\n", read_csr(mbadaddr));

			for (i = 1; i < 31; i += 2) {
				printf("x%-2d: %08x, x%-2d: %08x\n", i, *(unsigned *)(sp + i * REGBYTES),
				       i + 1, *(unsigned *)(sp + (i + 1) * REGBYTES));
			}

			for (i = 0; i < 31; i += 2)
				printf("0x%lx: %08x, %08x\n", ((read_csr(mepc)/4) *4 + i * REGBYTES -16),
					*(unsigned *)((read_csr(mepc)/4) *4 + i * REGBYTES -16),
				       *(unsigned *)((read_csr(mepc)/4) *4 + (i + 1) * REGBYTES -16));
			printf("Dump Stack: \n");
			vTaskDumpStack(NULL);
#ifdef CONFIG_DEBUG_COREDUMP
			*(uint32_t *)(sp + 32 * REGBYTES) = read_csr(mstatus);
			*(uint32_t *)(sp + 33 * REGBYTES) = read_csr(mepc);
			coredump(0, (void *)sp);
#endif
			//_exit(mcause);
			/*
			 * The while loop is necessary for risc-v trap handler.
			 */
			/* coverity[no_escape] */
			do {}while(1);
	}

	//fix mepc and return
	unsigned long epc = read_csr(mepc);

	write_csr(mepc,epc+4);
	return sp;
}

void vPortEnterCritical( void );
void vPortEnterCritical( void )
{
	//printf("vPortEnterCritical\n");
	#if USER_MODE_TASKS
		ECALL(IRQ_DISABLE);
	#else
		portDISABLE_INTERRUPTS();
		//eclic_set_mth ((configMAX_SYSCALL_INTERRUPT_PRIORITY)<<4);
	#endif

	uxCriticalNesting++;
}
/*-----------------------------------------------------------*/

void vPortExitCritical( void );
void vPortExitCritical( void )
{
	configASSERT( uxCriticalNesting );
	/*
	 * INTEGER_OVERFLOW is protected by configASSERT.
	 */
	/* coverity[INTEGER_OVERFLOW] */
	uxCriticalNesting--;
	if ( uxCriticalNesting == 0 )
	{
		#if USER_MODE_TASKS
			ECALL(IRQ_ENABLE);
		#else
			//eclic_set_mth (0);
			portENABLE_INTERRUPTS()	;
		#endif
	}
	return;
}
/*-----------------------------------------------------------*/


/*-----------------------------------------------------------*/

/* Clear current interrupt mask and set given mask */
void vPortClearInterruptMask(int int_mask)
{
#ifdef CONFIG_N200_REVA
	write_csr(mie,int_mask);
#else
	eclic_set_mth (int_mask);
#endif
}
/*-----------------------------------------------------------*/

/* Set interrupt mask and return current interrupt enable register */
int xPortSetInterruptMask()
{
	int int_mask=0;
#ifdef CONFIG_N200_REVA
	int_mask = read_csr(mie);
	write_csr(mie,0);
#else
	int_mask=eclic_get_mth();
	eclic_set_mth ((configMAX_SYSCALL_INTERRUPT_PRIORITY)<<4);
#endif
	return int_mask;
}

/*-----------------------------------------------------------*/
/*
 * See header file for description.
 */
extern void *memset(void *dest, int c, size_t len);

#if portHAS_STACK_OVERFLOW_CHECKING
StackType_t *pxPortInitialiseStack(StackType_t *pxTopOfStack, StackType_t *pxEndOfStack,
				TaskFunction_t pxCode, void *pvParameters)
{
#else
StackType_t *pxPortInitialiseStack( StackType_t *pxTopOfStack, TaskFunction_t pxCode, void *pvParameters )
{
#endif
	/* Simulate the stack frame as it would be created by a context switch
	interrupt. */

	memset(pxTopOfStack - 35,0,36*4);
	//register int *tp asm("x3");
#if portHAS_STACK_OVERFLOW_CHECKING
	*(pxTopOfStack - 1) = (StackType_t)pxEndOfStack;
	*(pxTopOfStack - 2) = (StackType_t)pxTopOfStack;
#endif
	pxTopOfStack -= 3;
	*pxTopOfStack = (portSTACK_TYPE)pxCode;			/* Start address */

	//set the initial mstatus value
	pxTopOfStack--;
#ifdef __riscv_flen
	MSTATUS_INIT |= MSTATUS_FS_INITIAL;
#endif
	*pxTopOfStack = MSTATUS_INIT;

	pxTopOfStack -= 22;
	*pxTopOfStack = (portSTACK_TYPE)pvParameters;	/* Register a0 */
	//pxTopOfStack -= 7;
	//*pxTopOfStack = (portSTACK_TYPE)tp; /* Register thread pointer */
	//pxTopOfStack -= 2;
	pxTopOfStack -=9;
	*pxTopOfStack = (portSTACK_TYPE)prvTaskExitError; /* Register ra */
	pxTopOfStack--;

	return pxTopOfStack;
}
/*-----------------------------------------------------------*/

void prvTaskExitError(void)
{
	printf("bl30 task %s exit error\n", pcTaskGetName(xTaskGetCurrentTaskHandle()));

	/* A function that implements a task must not exit or attempt to return to
	 * its caller as there is nothing to return to. If a task wants to exit it
	 * should instead call vTaskDelete(NULL).
	 * Artificially force an assert() to be triggered if configASSERT() is
	 * defined, then stop here so application writers can catch the error.
	 */
	configASSERT(uxCriticalNesting == ~0UL);
	portDISABLE_INTERRUPTS();
	/*
	 * The for loop is necessary for matching freertos OS task exit error.
	 */
	/* coverity[no_escape] */
	for ( ;; )
		;
}
/*-----------------------------------------------------------*/

#ifdef CONFIG_AOCPU_ALIVE_DETECTION
static void vAOCPUAliveSet(void)
{
	AOCPU_ALIVE_REG_VAL_WR = xTaskGetTickCountFromISR();
}
#endif

/*Entry Point for Machine Timer Interrupt Handler*/
//Bob: add the function argument int_num
#ifdef CONFIG_N200_REVA
uint32_t vPortSysTickHandler(uint32_t int_num)
{
#else
void vPortSysTickHandler(void)
{
#endif
#ifdef configSOC_TIMER_AS_TICK
#else

	uint64_t then = 0;
#ifdef CONFIG_N200_REVA
	pic_disable_interrupt(PIC_INT_TMR);
#endif
	volatile uint64_t * mtime       = (uint64_t*) (TIMER_CTRL_ADDR + TIMER_MTIME);
	volatile uint64_t * mtimecmp    = (uint64_t*) (TIMER_CTRL_ADDR + TIMER_MTIMECMP);
	uint64_t now = *mtime;

	then = now + (configCPU_CLOCK_HZ / configTICK_RATE_HZ);
	*mtimecmp = then;

	/* Increment the RTOS tick. */
	if ( xTaskIncrementTick() != pdFALSE )
	{
		//portYIELD();
		vTaskSwitchContext();
	}

#ifdef CONFIG_AOCPU_ALIVE_DETECTION
	vAOCPUAliveSet();
#endif

#ifdef CONFIG_N200_REVA
	pic_enable_interrupt(PIC_INT_TMR);
	return int_num;
#endif

#endif
}
/*-----------------------------------------------------------*/

/*Entry Point for SOC Timer Interrupt Handler*/
void vPortSysTickHandler_soc(void)
{
#if (defined(CONFIG_AOCPU_PSO) && defined(RTCCTRL_TIMERA))
	REG32(SYSCTRL_TIMER) = (configCPU_CLOCK_HZ / configTICK_RATE_HZ - 1);
#endif

	/* Increment the RTOS tick. */
	if ( xTaskIncrementTick() != pdFALSE )
	{
		vTaskSwitchContext();
	}

#ifdef CONFIG_AOCPU_ALIVE_DETECTION
	vAOCPUAliveSet();
#endif
}

void vPortSetupTimer(void)
{
#ifdef configSOC_TIMER_AS_TICK
	uint32_t threshold;
	uint64_t reg;

	/* Register SoC Timer as systick soure timer */
	RegisterIrq(IRQ_NUM_TIMER, IRQ_TIMER_PROI, vPortSysTickHandler_soc);
	EnableIrq(IRQ_NUM_TIMER);

	/* Set timer interrupt frequency */
	threshold = configCPU_CLOCK_HZ / configTICK_RATE_HZ - 1;
	REG32(SYSCTRL_TIMER) = (threshold & 0xffff);

	/*Enable timer, set timer to periodic irq timer mode, set clock.*/
	reg = REG32(SYSTICK_TIMER_CTRL);
	reg &= ~(TIMER_EN | TIMER_MODE_IRQ_PERIO);
	reg |= SYSTICK_TIMER_CTRL_PARM;
	REG32(SYSTICK_TIMER_CTRL) = reg;
	#else
	// Set the machine timer
	//Bob: update it to TMR
	volatile uint64_t * mtime       = (uint64_t*) (TIMER_CTRL_ADDR + TIMER_MTIME);
	volatile uint64_t * mtimecmp    = (uint64_t*) (TIMER_CTRL_ADDR + TIMER_MTIMECMP);
	uint64_t now = *mtime;
	uint64_t then = now + (configCPU_CLOCK_HZ / configTICK_RATE_HZ);

	*mtimecmp = then;
	//print_eclic();
	#ifdef CONFIG_N200_REVA
	pic_enable_interrupt(PIC_INT_TMR);
	pic_set_priority(PIC_INT_TMR, 0x1);//Bob: set the TMR priority to the lowest
	#else
	uint8_t mtime_intattr;
	mtime_intattr=eclic_get_intattr (ECLIC_INT_MTIP);
	mtime_intattr|=ECLIC_INT_ATTR_SHV | ECLIC_INT_ATTR_MACH_MODE;
	mtime_intattr|= ECLIC_INT_ATTR_TRIG_EDGE;
	eclic_set_intattr(ECLIC_INT_MTIP,mtime_intattr);
	eclic_enable_interrupt (ECLIC_INT_MTIP);

	//eclic_set_nlbits(4);
	//eclic_set_irq_lvl_abs(ECLIC_INT_MTIP,1);
	eclic_set_intctrl(ECLIC_INT_MTIP, 10 << 4);
#endif
#endif
}
/*-----------------------------------------------------------*/

#ifdef CONFIG_AOCPU_BUSRESPERR_DETECTION
void vBusRespERRHandler(void)
{
#ifdef CONFIG_AOCPU_BUSRESPERR_WARNING
	printf("Warning! bl30 bus resp err: access limitation\n");
	printf("mepc: 0x%lx, mbadaddr: 0x%lx\n", read_csr(mepc), read_csr(mbadaddr));
#else
	printf("bl30 bus resp err: access limitation, stop!\n");
	printf("mepc: 0x%lx, mbadaddr: 0x%lx\n", read_csr(mepc), read_csr(mbadaddr));
	/*
	 * The while loop is necessary for handling the bus error.
	 */
	/* coverity[no_escape] */
	do {} while (1);
#endif
}
#endif

/* Replace yield with generating soft interrupt pending instead
 * of ECALL, which causing IRQ interrupted by task switch.
 */
#ifdef CONFIG_N200_REVA
uint32_t vSoftIRQHandler(uint32_t int_num)
{
	volatile uint32_t *msip = (volatile uint32_t *)(TIMER_CTRL_ADDR + TIMER_MSIP);
#else
void vSoftIRQHandler(void)
{
	volatile uint8_t *msip = (volatile uint8_t *)(TIMER_CTRL_ADDR + TIMER_MSIP);
#endif
	/* clear software irq */
	*msip = 0;

	vTaskSwitchContext();

#ifdef CONFIG_N200_REVA
	return int_num;
#endif
}

void vGenerateSoftIRQ(void)
{
#ifdef CONFIG_N200_REVA
	volatile uint32_t *msip = (volatile uint32_t *)(TIMER_CTRL_ADDR + TIMER_MSIP);
#else
	volatile uint8_t *msip = (volatile uint8_t *)(TIMER_CTRL_ADDR + TIMER_MSIP);
#endif
	/* generate software irq */
	*msip = 1;
}

static void vPortSetupSoftIRQ(void)
{
#ifdef CONFIG_N200_REVA
	pic_enable_interrupt(PIC_INT_SFT);
	pic_set_priority(PIC_INT_SFT, 0x1);
#else
	uint8_t msip_intattr;

	msip_intattr = eclic_get_intattr(ECLIC_INT_MSIP);
	msip_intattr |= ECLIC_INT_ATTR_SHV | ECLIC_INT_ATTR_MACH_MODE;
	msip_intattr |= ECLIC_INT_ATTR_TRIG_EDGE;
	eclic_set_intattr(ECLIC_INT_MSIP, msip_intattr);
	eclic_enable_interrupt(ECLIC_INT_MSIP);

	eclic_set_intctrl(ECLIC_INT_MSIP, 10 << 4);
#endif
}

#if (configUSE_TICKLESS_IDLE == 1)
#define TICKLESS_DBG(...) //printf(__VA_ARGS__)
/*
 * The number of SysTick increments that make up one tick period.
 */
static TickType_t ulTimerCountsForOneTick;

/*
 * The maximum number of tick periods that can be suppressed is limited by the
 * 24 bit resolution of the SysTick timer.
 */
static TickType_t xMaximumPossibleSuppressedTicks;

/*
 * Compensate for the CPU cycles that pass while the SysTick is stopped (low
 * power functionality only.
 * The value needs to be calculated by each SoC.
 */
static uint32_t ulStoppedTimerCompensation = AO_TIMER_COMPENSATION_STR_B_WFI;
static uint32_t ulStoppedTimerCompensation_A = AO_TIMER_COMPENSATION_STR_A_WFI;

#define portMAX_BIT_NUMBER 0xffffffff
#endif

void vPortSetup(void)
{
#if (configUSE_TICKLESS_IDLE == 1)
	ulTimerCountsForOneTick = AO_TIMER_COUNT_ONE_TICK_NORMAL;
	xMaximumPossibleSuppressedTicks = portMAX_BIT_NUMBER / ulTimerCountsForOneTick;
#endif
	vPortSetupTimer();
	vPortSetupSoftIRQ();
	uxCriticalNesting = 0;
}
/*-----------------------------------------------------------*/

#if (configUSE_TICKLESS_IDLE == 1)

#ifdef configSOC_TIMER_AS_TICK
static inline uint32_t SysTick_GetLeftValue(void)
{
	return (REG32(SYSCTRL_TIMER) - REG32(SYSCTRL_TIMER_CNT));
}
#else
static inline void SysTimer_SetCompareValue(uint64_t value)
{
	volatile uint32_t *mtimecmp_lo = (uint32_t *)(TIMER_CTRL_ADDR + TIMER_MTIMECMP);
	volatile uint32_t *mtimecmp_hi = (uint32_t *)(TIMER_CTRL_ADDR + TIMER_MTIMECMP + 4);

	*mtimecmp_lo = -1;
	*mtimecmp_hi = (uint32_t)(value >> 32);
	*mtimecmp_lo = (uint32_t)(value);
}

static inline uint64_t SysTimer_GetCompareValue(void)
{
	uint64_t mtimecmp;
	uint32_t mtimecmp_lo = *(uint32_t *)(TIMER_CTRL_ADDR + TIMER_MTIMECMP);
	uint32_t mtimecmp_hi = *(uint32_t *)(TIMER_CTRL_ADDR + TIMER_MTIMECMP + 4);

	mtimecmp = ((uint64_t)mtimecmp_hi << 32) | mtimecmp_lo;

	return mtimecmp;
}
#endif

static inline void SysTick_Start(void)
{
#ifdef configSOC_TIMER_AS_TICK
	REG32(SYSTICK_TIMER_CTRL) |= (TIMER_EN);
#else
	mtime_start();
#endif
}

static inline void SysTick_Stop(void)
{
#ifdef configSOC_TIMER_AS_TICK
	REG32(SYSTICK_TIMER_CTRL) &= ~(TIMER_EN);
#else
	mtime_stop();
#endif
}

static inline void SysTick_Reload(uint64_t reload_val)
{
#ifdef configSOC_TIMER_AS_TICK
	SysTick_Start();
#ifdef RTCCTRL_TIMERA
	REG32(SYSCTRL_TIMER) = (uint32_t)reload_val - 1;
#else
	REG32(SYSCTRL_TIMER) = (uint16_t)reload_val - 1;
#endif
#else
	volatile uint32_t *mtime_lo = (uint32_t *)(TIMER_CTRL_ADDR + TIMER_MTIME);
	volatile uint32_t *mtime_hi = (uint32_t *)(TIMER_CTRL_ADDR + TIMER_MTIME + 4);

	uint64_t now = get_timer_value();
	uint64_t then = now + reload_val;

	if (then > now)
		SysTimer_SetCompareValue(then);
	else {
		*mtime_hi = 0;
		*mtime_lo = 0;
		SysTimer_SetCompareValue(reload_val);
	}
#endif
}

__weak void vPortSuppressTicksAndSleep(TickType_t xExpectedIdleTime)
{
	uint32_t ulCompleteTickPeriods, ulCompletedSysTickDecrements;
	TickType_t xModifiableIdleTime;
	uint64_t ulReloadValue;
	uint64_t ulOneTickLeftValue;
#ifdef CONFIG_AO_TICKLESS_TIMER_FREQ_SWITCH
	uint32_t ulTimerOldFreq = AO_TICKLESS_TIMER_FREQ_NORMAL, ulTimerCurFreq;
#endif

	TICKLESS_DBG("Enter TickLess %d\n", (uint32_t)xExpectedIdleTime);

	/* Make sure the SysTick reload value does not overflow the counter. */
	if (xExpectedIdleTime > xMaximumPossibleSuppressedTicks)
		xExpectedIdleTime = xMaximumPossibleSuppressedTicks;

	/* Stop the SysTick momentarily. The time the SysTick is stopped for
	 * is accounted for as best it can be, but using the tickless mode will
	 * inevitably result in some tiny drift of the time maintained by the
	 * kernel with respect to calendar time.
	 */
	SysTick_Stop();

#ifdef configSOC_TIMER_AS_TICK
	ulOneTickLeftValue = SysTick_GetLeftValue();
#else
	ulOneTickLeftValue = SysTimer_GetCompareValue() - get_timer_value();
#endif
	TICKLESS_DBG("ulOneTickLeftValue %d\n", (uint32_t)ulOneTickLeftValue);

	/* Enter a critical section but don't use the taskENTER_CRITICAL()
	 * method as that will mask interrupts that should exit sleep mode.
	 */
	portDISABLE_INTERRUPTS();
	asm volatile ("fence iorw,iorw" ::: "memory");

	/* If a context switch is pending or a task is waiting for the scheduler
	 * to be unsuspended then abandon the low power entry.
	 */
	if (eTaskConfirmSleepModeStatus() == eAbortSleep) {
#ifndef configSOC_TIMER_AS_TICK
		/* Restart from whatever is left in the count register to complete
		 * this tick period.
		 */
		/* Restart SysTick. */
		SysTick_Start();
#endif

		/* Reset the reload register to the value required for normal tick periods. */
		SysTick_Reload(ulOneTickLeftValue);

		/* Re-enable interrupts - see comments above the cpsid instruction()
		 * above.
		 */
		portENABLE_INTERRUPTS();
	} else {
		/* Calculate the reload value required to wait xExpectedIdleTime
		 * tick periods. -1 is used because this code will execute part way
		 * through one of the tick periods.
		 */
		ulReloadValue = (ulTimerCountsForOneTick * (xExpectedIdleTime - 1UL)) +
				ulOneTickLeftValue;
		if (ulReloadValue > ulStoppedTimerCompensation)
			ulReloadValue -= ulStoppedTimerCompensation;

#ifdef CONFIG_AO_TICKLESS_TIMER_FREQ_SWITCH
		/* Frequency of aocpu tick timer would be changed for lower power consumption
		 * during WFI. ulTimerCountsForOneTick should be updated for systick reload.
		 * Because we know the new tick timer frequency is less than normal, so
		 * xMaximumPossibleSuppressedTicks would be larger, and there's no need
		 * to recompare xExpectedIdleTime.
		 */
		ulTimerCurFreq = xGetTicklessTimerNewFreq();
		if (ulTimerOldFreq != ulTimerCurFreq) {
			ulTimerCountsForOneTick = AO_TIMER_COUNT_ONE_TICK_STR;
			ulReloadValue = ulReloadValue * AO_TIMER_COUNT_ONE_TICK_STR /
				AO_TIMER_COUNT_ONE_TICK_NORMAL;
		}
#endif

		/* Set the new reload value. */
		SysTick_Reload(ulReloadValue);

		/* Restart SysTick. */
		SysTick_Start();

		/* Sleep until something happens. configPRE_SLEEP_PROCESSING() can
		 * set its parameter to 0 to indicate that its implementation contains
		 * its own wait for interrupt or wait for event instruction, and so wfi
		 * should not be executed again. However, the original expected idle
		 * time variable must remain unmodified, so a copy is taken.
		 */
		xModifiableIdleTime = xExpectedIdleTime;
		configPRE_SLEEP_PROCESSING(&xModifiableIdleTime);

		if (xModifiableIdleTime > 0)
			asm volatile ("wfi");

		SysTick_Stop();

		configPOST_SLEEP_PROCESSING(xExpectedIdleTime);

		/* Determine if SysTimer Interrupt is not yet happened, (in which case an
		 * interrupt other than the SysTick must have brought the system out of
		 * sleep mode).
		 */
#ifdef configSOC_TIMER_AS_TICK
		if (eclic_get_pending(GetIrqInner(IRQ_NUM_TIMER))) {
#else
		if (eclic_get_pending(ECLIC_INT_MTIP)) {
#endif
			/* As the pending tick will be processed as soon as this
			 * function exits, the tick value maintained by the tick is stepped
			 * forward by one less than the time spent waiting.
			 */
			ulCompleteTickPeriods = xExpectedIdleTime - 1UL;
			ulTimerCountsForOneTick = AO_TIMER_COUNT_ONE_TICK_NORMAL;
			TICKLESS_DBG("TickLess - SysTimer Interrupt Entered!\n");
		} else {
			/* Something other than the tick interrupt ended the sleep.
			 * Work out how long the sleep lasted rounded to complete tick
			 * periods (not the ulReload value which accounted for part ticks).
			 */
#ifdef configSOC_TIMER_AS_TICK
			ulCompletedSysTickDecrements = xExpectedIdleTime * ulTimerCountsForOneTick
						- SysTick_GetLeftValue();
#else
			ulCompletedSysTickDecrements = xExpectedIdleTime * ulTimerCountsForOneTick
						- (SysTimer_GetCompareValue() - get_timer_value());
#endif
			/* How many complete tick periods passed while the processor was waiting */
			ulCompleteTickPeriods = ulCompletedSysTickDecrements /
						ulTimerCountsForOneTick;

#ifdef CONFIG_AO_TICKLESS_TIMER_FREQ_SWITCH
			/* Frequency of aocpu tick timer would be restored to normal. */
			ulTimerOldFreq = ulTimerCurFreq;
			ulStoppedTimerCompensation_A = AO_TIMER_COMPENSATION_STR_A_WFI;
			if (ulTimerOldFreq != AO_TICKLESS_TIMER_FREQ_NORMAL) {
				ulCompletedSysTickDecrements *= AO_TIMER_COUNT_ONE_TICK_RATIO;
				ulTimerCountsForOneTick = AO_TIMER_COUNT_ONE_TICK_NORMAL;
				ulStoppedTimerCompensation_A = AO_TIMER_COMPENSATION_STR_A_WFI_32K;
			}
#endif
			/* The reload value is set to whatever fraction of a single tick period
			 * remains.
			 */
			ulReloadValue = (ulCompleteTickPeriods + 1) * ulTimerCountsForOneTick
					- ulCompletedSysTickDecrements;
			if (ulReloadValue > ulStoppedTimerCompensation_A)
				ulReloadValue -= ulStoppedTimerCompensation_A;

			SysTick_Reload(ulReloadValue);
			TICKLESS_DBG("TickLess - External Interrupt Happened!\n");
		}

		TICKLESS_DBG("End TickLess %d\n", (uint32_t)ulCompleteTickPeriods);
		vTaskStepTick(ulCompleteTickPeriods);

		/* Restart SysTick */
		SysTick_Start();

		/* Exit with interrupts enabled. */
		portENABLE_INTERRUPTS();
	}
}

#endif /* #if configUSE_TICKLESS_IDLE */
/*-----------------------------------------------------------*/

void vAssertCalled(const char *pcFileName, uint32_t ulLine)
{
	taskDISABLE_INTERRUPTS();
	printf("ASSERT: %s %d\n", pcFileName, ulLine);
	/*
	 * The for loop is necessary for matching Freertos OS assert logic.
	 */
	/* coverity[no_escape] */
	for (;;)
		;
}

