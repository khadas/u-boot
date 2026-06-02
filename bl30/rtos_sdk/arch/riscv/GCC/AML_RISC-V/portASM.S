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

#include "soc.h"
#include "riscv_encoding.h"
#include "n200_timer.h"
#ifndef CONFIG_N200_REVA
#include "n200_eclic.h"
#else
#include "n200_pic_tmr.h"
//#include "riscv_bits.h"
#endif

//#include "portmacro.h"

# define STORE    sw
# define LOAD     lw
# define REGBYTES 4

#if __riscv_flen == 64
#define FPSTORE fsd
#define FPLOAD fld
#define LOG_FPREGBYTES 3
#define MSTATUS_FS_DIRTY    0x00006000
#define FPREGBYTES (1 << LOG_FPREGBYTES)
#elif __riscv_flen == 32
#define FPSTORE fsw
#define FPLOAD flw
#define LOG_FPREGBYTES 2
#define MSTATUS_FS_DIRTY    0x00006000
#define FPREGBYTES (1 << LOG_FPREGBYTES)
#endif

#define INT_MASK 0x7FFFFFFF

.section      .text.entry
.align 4

.global portSAVE_CONTEXT
.global portRESTORE_CONTEXT
.global xPortStartScheduler
.global vPortYield
.global vPortEndScheduler
.global DISABLE_MIE

/* Macro for saving task context */
.macro pushREGFILE
	/* make room in stack */
	addi	sp, sp, -REGBYTES * 36

	/* Save Context */
	STORE	x1, 1 * REGBYTES(sp)
	STORE	x2, 2 * REGBYTES(sp)
	//STORE	x3, 3 * REGBYTES(sp)
	STORE	x4, 4 * REGBYTES(sp)
	STORE	x5, 5 * REGBYTES(sp)
	STORE	x6, 6 * REGBYTES(sp)
	STORE	x7, 7 * REGBYTES(sp)
	STORE	x8, 8 * REGBYTES(sp)
	STORE	x9, 9 * REGBYTES(sp)
	STORE	x10, 10 * REGBYTES(sp)
	STORE	x11, 11 * REGBYTES(sp)
	STORE	x12, 12 * REGBYTES(sp)
	STORE	x13, 13 * REGBYTES(sp)
	STORE	x14, 14 * REGBYTES(sp)
	STORE	x15, 15 * REGBYTES(sp)
#ifndef __riscv_32e
	STORE	x16, 16 * REGBYTES(sp)
	STORE	x17, 17 * REGBYTES(sp)
	STORE	x18, 18 * REGBYTES(sp)
	STORE	x19, 19 * REGBYTES(sp)
	STORE	x20, 20 * REGBYTES(sp)
	STORE	x21, 21 * REGBYTES(sp)
	STORE	x22, 22 * REGBYTES(sp)
	STORE	x23, 23 * REGBYTES(sp)
	STORE	x24, 24 * REGBYTES(sp)
	STORE	x25, 25 * REGBYTES(sp)
	STORE	x26, 26 * REGBYTES(sp)
	STORE	x27, 27 * REGBYTES(sp)
	STORE	x28, 28 * REGBYTES(sp)
	STORE	x29, 29 * REGBYTES(sp)
	STORE	x30, 30 * REGBYTES(sp)
	STORE	x31, 31 * REGBYTES(sp)
#endif
.endm

.macro pushREGFILE_Caller
	/* make room in stack */
	addi	sp, sp, -REGBYTES * 36

	/* Save Context */
	STORE	x1, 1 * REGBYTES(sp)
	//STORE	x2, 2 * REGBYTES(sp)
	////STORE	x3, 3 * REGBYTES(sp)
	//STORE	x4, 4 * REGBYTES(sp)
	STORE	x5, 5 * REGBYTES(sp)
	STORE	x6, 6 * REGBYTES(sp)
	STORE	x7, 7 * REGBYTES(sp)
	//STORE	x8, 8 * REGBYTES(sp)
	//STORE	x9, 9 * REGBYTES(sp)
	STORE	x10, 10 * REGBYTES(sp)
	STORE	x11, 11 * REGBYTES(sp)
	STORE	x12, 12 * REGBYTES(sp)
	STORE	x13, 13 * REGBYTES(sp)
	STORE	x14, 14 * REGBYTES(sp)
	STORE	x15, 15 * REGBYTES(sp)
#ifndef  __riscv_32e
	STORE	x16, 16 * REGBYTES(sp)
	STORE	x17, 17 * REGBYTES(sp)
	//STORE	x18, 18 * REGBYTES(sp)
	//STORE	x19, 19 * REGBYTES(sp)
	//STORE	x20, 20 * REGBYTES(sp)
	//STORE	x21, 21 * REGBYTES(sp)
	//STORE	x22, 22 * REGBYTES(sp)
	//STORE	x23, 23 * REGBYTES(sp)
	//STORE	x24, 24 * REGBYTES(sp)
	//STORE	x25, 25 * REGBYTES(sp)
	//STORE	x26, 26 * REGBYTES(sp)
	//STORE	x27, 27 * REGBYTES(sp)
	STORE	x28, 28 * REGBYTES(sp)
	STORE	x29, 29 * REGBYTES(sp)
	STORE	x30, 30 * REGBYTES(sp)
	STORE	x31, 31 * REGBYTES(sp)
	#endif
.endm

/* Macro for saving task context */
.macro pushREGFILE_Callee

	/* Save Context */
	//STORE	x1, 1 * REGBYTES(sp)
	STORE	x2, 2 * REGBYTES(sp)
	////STORE	x3, 3 * REGBYTES(sp)
	STORE	x4, 4 * REGBYTES(sp)
//	STORE	x5, 5 * REGBYTES(sp)
	//STORE	x6, 6 * REGBYTES(sp)
	//STORE	x7, 7 * REGBYTES(sp)
	STORE	x8, 8 * REGBYTES(sp)
	STORE	x9, 9 * REGBYTES(sp)
	//STORE	x10, 10 * REGBYTES(sp)
	//STORE	x11, 11 * REGBYTES(sp)
	//STORE	x12, 12 * REGBYTES(sp)
	//STORE	x13, 13 * REGBYTES(sp)
	//STORE	x14, 14 * REGBYTES(sp)
	//STORE	x15, 15 * REGBYTES(sp)
	//STORE	x16, 16 * REGBYTES(sp)
	//STORE	x17, 17 * REGBYTES(sp)
#ifndef __riscv_32e
	STORE	x18, 18 * REGBYTES(sp)
	STORE	x19, 19 * REGBYTES(sp)
	STORE	x20, 20 * REGBYTES(sp)
	STORE	x21, 21 * REGBYTES(sp)
	STORE	x22, 22 * REGBYTES(sp)
	STORE	x23, 23 * REGBYTES(sp)
	STORE	x24, 24 * REGBYTES(sp)
	STORE	x25, 25 * REGBYTES(sp)
	STORE	x26, 26 * REGBYTES(sp)
	STORE	x27, 27 * REGBYTES(sp)
	//STORE	x28, 28 * REGBYTES(sp)
	//STORE	x29, 29 * REGBYTES(sp)
	//STORE	x30, 30 * REGBYTES(sp)
	//STORE	x31, 31 * REGBYTES(sp)
#endif
.endm


/* Macro for restoring task context */
.macro popREGFILE

	/* Restore registers,
	Skip global pointer because that does not change */
	LOAD	x1, 1 * REGBYTES(sp)
	//LOAD 	x3, 3 * REGBYTES(sp)
	LOAD	x4, 4 * REGBYTES(sp)
	LOAD	x5, 5 * REGBYTES(sp)
	LOAD	x6, 6 * REGBYTES(sp)
	LOAD	x7, 7 * REGBYTES(sp)
	LOAD	x8, 8 * REGBYTES(sp)
	LOAD	x9, 9 * REGBYTES(sp)
	LOAD	x10, 10 * REGBYTES(sp)
	LOAD	x11, 11 * REGBYTES(sp)
	LOAD	x12, 12 * REGBYTES(sp)
	LOAD	x13, 13 * REGBYTES(sp)
	LOAD	x14, 14 * REGBYTES(sp)
	LOAD	x15, 15 * REGBYTES(sp)
#ifndef __riscv_32e
	LOAD	x16, 16 * REGBYTES(sp)
	LOAD	x17, 17 * REGBYTES(sp)
	LOAD	x18, 18 * REGBYTES(sp)
	LOAD	x19, 19 * REGBYTES(sp)
	LOAD	x20, 20 * REGBYTES(sp)
	LOAD	x21, 21 * REGBYTES(sp)
	LOAD	x22, 22 * REGBYTES(sp)
	LOAD	x23, 23 * REGBYTES(sp)
	LOAD	x24, 24 * REGBYTES(sp)
	LOAD	x25, 25 * REGBYTES(sp)
	LOAD	x26, 26 * REGBYTES(sp)
	LOAD	x27, 27 * REGBYTES(sp)
	LOAD	x28, 28 * REGBYTES(sp)
	LOAD	x29, 29 * REGBYTES(sp)
	LOAD	x30, 30 * REGBYTES(sp)
	LOAD	x31, 31 * REGBYTES(sp)
#endif
	addi	sp, sp, REGBYTES * 36
.endm

.macro popREGFILE_Caller

	/* Restore registers,
	Skip global pointer because that does not change */
	LOAD	x1, 1 * REGBYTES(sp)
	////LOAD 	x3, 3 * REGBYTES(sp)
	//LOAD	x4, 4 * REGBYTES(sp)
	LOAD	x5, 5 * REGBYTES(sp)
	LOAD	x6, 6 * REGBYTES(sp)
	LOAD	x7, 7 * REGBYTES(sp)
	//LOAD	x8, 8 * REGBYTES(sp)
	//LOAD	x9, 9 * REGBYTES(sp)
	LOAD	x10, 10 * REGBYTES(sp)
	LOAD	x11, 11 * REGBYTES(sp)
	LOAD	x12, 12 * REGBYTES(sp)
	LOAD	x13, 13 * REGBYTES(sp)
	LOAD	x14, 14 * REGBYTES(sp)
	LOAD	x15, 15 * REGBYTES(sp)
#ifndef __riscv_32e
	LOAD	x16, 16 * REGBYTES(sp)
	LOAD	x17, 17 * REGBYTES(sp)
	//LOAD	x18, 18 * REGBYTES(sp)
	//LOAD	x19, 19 * REGBYTES(sp)
	//LOAD	x20, 20 * REGBYTES(sp)
	//LOAD	x21, 21 * REGBYTES(sp)
	//LOAD	x22, 22 * REGBYTES(sp)
	//LOAD	x23, 23 * REGBYTES(sp)
	//LOAD	x24, 24 * REGBYTES(sp)
	//LOAD	x25, 25 * REGBYTES(sp)
	//LOAD	x26, 26 * REGBYTES(sp)
	//LOAD	x27, 27 * REGBYTES(sp)
	LOAD	x28, 28 * REGBYTES(sp)
	LOAD	x29, 29 * REGBYTES(sp)
	LOAD	x30, 30 * REGBYTES(sp)
	LOAD	x31, 31 * REGBYTES(sp)
#endif
	addi	sp, sp, REGBYTES * 36
.endm
###############################################

###############################################
#if defined(__riscv_flen)
.macro pushFPREGFILE
	/* Save fp registers and fcsr */
	addi sp, sp, -(2 * REGBYTES)
	STORE t0,   0 * REGBYTES(sp)
	csrr  t0, CSR_FCSR
	STORE t0,   1 * REGBYTES(sp)
	LOAD t0, 0 * REGBYTES(sp)
	addi sp, sp, (1 * REGBYTES)
	addi sp, sp, -(32 * FPREGBYTES)
	FPSTORE f0 , 0  * FPREGBYTES(sp)
	FPSTORE f1 , 1  * FPREGBYTES(sp)
	FPSTORE f2 , 2  * FPREGBYTES(sp)
	FPSTORE f3 , 3  * FPREGBYTES(sp)
	FPSTORE f4 , 4  * FPREGBYTES(sp)
	FPSTORE f5 , 5  * FPREGBYTES(sp)
	FPSTORE f6 , 6  * FPREGBYTES(sp)
	FPSTORE f7 , 7  * FPREGBYTES(sp)
	FPSTORE f8 , 8  * FPREGBYTES(sp)
	FPSTORE f9 , 9  * FPREGBYTES(sp)
	FPSTORE f10, 10 * FPREGBYTES(sp)
	FPSTORE f11, 11 * FPREGBYTES(sp)
	FPSTORE f12, 12 * FPREGBYTES(sp)
	FPSTORE f13, 13 * FPREGBYTES(sp)
	FPSTORE f14, 14 * FPREGBYTES(sp)
	FPSTORE f15, 15 * FPREGBYTES(sp)
	FPSTORE f16, 16 * FPREGBYTES(sp)
	FPSTORE f17, 17 * FPREGBYTES(sp)
	FPSTORE f18, 18 * FPREGBYTES(sp)
	FPSTORE f19, 19 * FPREGBYTES(sp)
	FPSTORE f20, 20 * FPREGBYTES(sp)
	FPSTORE f21, 21 * FPREGBYTES(sp)
	FPSTORE f22, 22 * FPREGBYTES(sp)
	FPSTORE f23, 23 * FPREGBYTES(sp)
	FPSTORE f24, 24 * FPREGBYTES(sp)
	FPSTORE f25, 25 * FPREGBYTES(sp)
	FPSTORE f26, 26 * FPREGBYTES(sp)
	FPSTORE f27, 27 * FPREGBYTES(sp)
	FPSTORE f28, 28 * FPREGBYTES(sp)
	FPSTORE f29, 29 * FPREGBYTES(sp)
	FPSTORE f30, 30 * FPREGBYTES(sp)
	FPSTORE f31, 31 * FPREGBYTES(sp)
.endm
###############################################

.macro pushFPREGFILE_Caller
	/* Save fp registers and fcsr */
	addi sp, sp, -(2 * REGBYTES)
	STORE t0,   0 * REGBYTES(sp)
	csrr  t0, CSR_FCSR
	STORE t0,   1 * REGBYTES(sp)
	LOAD t0, 0 * REGBYTES(sp)
	addi sp, sp, (1 * REGBYTES)
	addi sp, sp, -(20 * FPREGBYTES)
	FPSTORE f0 , 0  * FPREGBYTES(sp)
	FPSTORE f1 , 1  * FPREGBYTES(sp)
	FPSTORE f2 , 2  * FPREGBYTES(sp)
	FPSTORE f3 , 3  * FPREGBYTES(sp)
	FPSTORE f4 , 4  * FPREGBYTES(sp)
	FPSTORE f5 , 5  * FPREGBYTES(sp)
	FPSTORE f6 , 6  * FPREGBYTES(sp)
	FPSTORE f7 , 7  * FPREGBYTES(sp)
	FPSTORE f10, 8 * FPREGBYTES(sp)
	FPSTORE f11, 9 * FPREGBYTES(sp)
	FPSTORE f12, 10 * FPREGBYTES(sp)
	FPSTORE f13, 11 * FPREGBYTES(sp)
	FPSTORE f14, 12 * FPREGBYTES(sp)
	FPSTORE f15, 13 * FPREGBYTES(sp)
	FPSTORE f16, 14 * FPREGBYTES(sp)
	FPSTORE f17, 15 * FPREGBYTES(sp)
	FPSTORE f28, 16 * FPREGBYTES(sp)
	FPSTORE f29, 17 * FPREGBYTES(sp)
	FPSTORE f30, 18 * FPREGBYTES(sp)
	FPSTORE f31, 19 * FPREGBYTES(sp)
.endm
###############################################

.macro popFPREGFILE
	/* Restore fp registers and fcsr */
	FPLOAD f0 , 0  * FPREGBYTES(sp)
	FPLOAD f1 , 1  * FPREGBYTES(sp)
	FPLOAD f2 , 2  * FPREGBYTES(sp)
	FPLOAD f3 , 3  * FPREGBYTES(sp)
	FPLOAD f4 , 4  * FPREGBYTES(sp)
	FPLOAD f5 , 5  * FPREGBYTES(sp)
	FPLOAD f6 , 6  * FPREGBYTES(sp)
	FPLOAD f7 , 7  * FPREGBYTES(sp)
	FPLOAD f8 , 8  * FPREGBYTES(sp)
	FPLOAD f9 , 9  * FPREGBYTES(sp)
	FPLOAD f10, 10 * FPREGBYTES(sp)
	FPLOAD f11, 11 * FPREGBYTES(sp)
	FPLOAD f12, 12 * FPREGBYTES(sp)
	FPLOAD f13, 13 * FPREGBYTES(sp)
	FPLOAD f14, 14 * FPREGBYTES(sp)
	FPLOAD f15, 15 * FPREGBYTES(sp)
	FPLOAD f16, 16 * FPREGBYTES(sp)
	FPLOAD f17, 17 * FPREGBYTES(sp)
	FPLOAD f18, 18 * FPREGBYTES(sp)
	FPLOAD f19, 19 * FPREGBYTES(sp)
	FPLOAD f20, 20 * FPREGBYTES(sp)
	FPLOAD f21, 21 * FPREGBYTES(sp)
	FPLOAD f22, 22 * FPREGBYTES(sp)
	FPLOAD f23, 23 * FPREGBYTES(sp)
	FPLOAD f24, 24 * FPREGBYTES(sp)
	FPLOAD f25, 25 * FPREGBYTES(sp)
	FPLOAD f26, 26 * FPREGBYTES(sp)
	FPLOAD f27, 27 * FPREGBYTES(sp)
	FPLOAD f28, 28 * FPREGBYTES(sp)
	FPLOAD f29, 29 * FPREGBYTES(sp)
	FPLOAD f30, 30 * FPREGBYTES(sp)
	FPLOAD f31, 31 * FPREGBYTES(sp)
	addi sp, sp, (32 * FPREGBYTES)

	addi sp, sp, -(1 * REGBYTES)
	STORE t0,   0 * REGBYTES(sp)
	LOAD  t0,   1 * REGBYTES(sp)
	csrw  CSR_FCSR, t0
	LOAD t0,   0 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
.endm
###############################################

.macro popFPREGFILE_Caller
	/* Restore fp registers and fcsr */
	FPLOAD f0 , 0  * FPREGBYTES(sp)
	FPLOAD f1 , 1  * FPREGBYTES(sp)
	FPLOAD f2 , 2  * FPREGBYTES(sp)
	FPLOAD f3 , 3  * FPREGBYTES(sp)
	FPLOAD f4 , 4  * FPREGBYTES(sp)
	FPLOAD f5 , 5  * FPREGBYTES(sp)
	FPLOAD f6 , 6  * FPREGBYTES(sp)
	FPLOAD f7 , 7  * FPREGBYTES(sp)
	FPLOAD f10, 8 * FPREGBYTES(sp)
	FPLOAD f11, 9 * FPREGBYTES(sp)
	FPLOAD f12, 10 * FPREGBYTES(sp)
	FPLOAD f13, 11 * FPREGBYTES(sp)
	FPLOAD f14, 12 * FPREGBYTES(sp)
	FPLOAD f15, 13 * FPREGBYTES(sp)
	FPLOAD f16, 14 * FPREGBYTES(sp)
	FPLOAD f17, 15 * FPREGBYTES(sp)
	FPLOAD f28, 16 * FPREGBYTES(sp)
	FPLOAD f29, 17 * FPREGBYTES(sp)
	FPLOAD f30, 18 * FPREGBYTES(sp)
	FPLOAD f31, 19 * FPREGBYTES(sp)
	addi sp, sp, (20 * FPREGBYTES)

	addi sp, sp, -(1 * REGBYTES)
	STORE t0,   0 * REGBYTES(sp)
	LOAD  t0,   1 * REGBYTES(sp)
	csrw  CSR_FCSR, t0
	LOAD t0,   0 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
.endm
#endif
###############################################

###############################################
/*saves mstatus and tcb	*/
.macro portSAVE_CONTEXT_EXCP
	.global	pxCurrentTCB
		/* Store mstatus */
	csrr	t0, mstatus	//pointer
	STORE	t0, 32 * REGBYTES(sp)

	csrr	t0, mepc	//pointer
	STORE	t0, 33 * REGBYTES(sp)

#ifdef CONFIG_RISCV_HW_STACK
	csrr	t0, mstack_base
	STORE t0,  34 * REGBYTES(sp)
	csrr	t0, mstack_bound
	STORE t0,  35 * REGBYTES(sp)
#endif
	//csrr t0,   CSR_MSUBM
	//STORE t0,  34*REGBYTES(sp)
	//csrr t0,  CSR_MCAUSE
	//STORE t0,  35*REGBYTES(sp)

	/* Store current stackpointer in task control block (TCB) */
	LOAD	t0, pxCurrentTCB	//pointer
	STORE	sp, 0x0(t0)
.endm


/*restore mstatus/mepc and tcb	*/
.macro portRESTORE_CONTEXT_EXCP
	.global	pxCurrentTCB
	/* Load stack pointer from the current TCB */
#ifdef CONFIG_RISCV_HW_STACK
	csrc mstack_ctl, 0x3
        fence
	LOAD	t0, pxCurrentTCB
	LOAD	sp, 0x0(t0)
	LOAD	t0, 34 * REGBYTES(sp)
	csrw    mstack_base, t0
	LOAD	t0, 35 * REGBYTES(sp)
	csrw    mstack_bound, t0
	csrs mstack_ctl, 0x3
        fence
#else
	LOAD	sp, pxCurrentTCB
	LOAD	sp, 0x0(sp)
#endif
	/* Load task program counter */
	LOAD	t0, 33 * REGBYTES(sp)
	csrw	mepc, t0
	/* Load saved mstatus */
	LOAD	t0, 32 * REGBYTES(sp)
	csrw	mstatus, t0

	//LOAD t0,  35*REGBYTES(sp)
	//csrw  CSR_MCAUSE, t0
	//LOAD t0,  34*REGBYTES(sp)
	//csrw CSR_MSUBM, t0
.endm


/*restore mstatus/mepc and tcb	*/
.macro portRESTORE_CONTEXT_EXCP_2
	.global	pxCurrentTCB
	/* Load stack pointer from the current TCB */
#ifdef CONFIG_RISCV_HW_STACK
	csrc mstack_ctl, 0x3
	fence
	LOAD	t0, pxCurrentTCB
	LOAD	sp, 0x0(t0)
	LOAD	t0, 34 * REGBYTES(sp)
	csrw    mstack_base, t0
	LOAD	t0, 35 * REGBYTES(sp)
	csrw    mstack_bound, t0
	csrs mstack_ctl, 0x3
	fence
#else
	LOAD	sp, pxCurrentTCB
	LOAD	sp, 0x0(sp)
#endif
	/* Load task program counter */
	LOAD	t0, 33 * REGBYTES(sp)
	csrw	mepc, t0
	/* Load saved mstatus */
	LOAD	t0, 32 * REGBYTES(sp)
	csrw	mstatus, t0

	//LOAD t0,  34*REGBYTES(sp)
	//csrw CSR_MSUBM, t0
.endm


/*saves istatus and tcb */
.macro portSAVE_CONTEXT_IRQ
	.global pxCurrentTCB

	//csrr t0,   CSR_MSUBM
	//STORE t0,  34*REGBYTES(sp)
	//csrr t0,  CSR_MCAUSE
	//STORE t0,  35*REGBYTES(sp)
#ifdef CONFIG_RISCV_HW_STACK
	csrr	t0, mstack_base
	STORE t0,  34 * REGBYTES(sp)
	csrr	t0, mstack_bound
	STORE t0,  35 * REGBYTES(sp)
#endif

	/* Store current stackpointer in task control block (TCB) */
	LOAD	 t0, pxCurrentTCB	 //pointer
	STORE	 sp, 0x0(t0)
.endm

 /*restore istatus/ipc and tcb	*/
.macro portRESTORE_CONTEXT_IRQ
	.global	pxCurrentTCB
	/* Load stack pointer from the current TCB */
#ifdef CONFIG_RISCV_HW_STACK
	csrc mstack_ctl, 0x3
	fence
	LOAD	t0, pxCurrentTCB
	LOAD	sp, 0x0(t0)
	LOAD	t0, 34 * REGBYTES(sp)
	csrw    mstack_base, t0
	LOAD	t0, 35 * REGBYTES(sp)
	csrw    mstack_bound, t0
	csrs mstack_ctl, 0x3
	fence
#else
	LOAD	sp, pxCurrentTCB
	LOAD	sp, 0x0(sp)
#endif

	//LOAD t0,  35*REGBYTES(sp)
 	//csrw  CSR_MCAUSE, t0
//	LOAD t0,  34*REGBYTES(sp)
//	csrw CSR_MSUBM, t0
.endm


/* Saves current error program counter (EPC) as task program counter */
.macro portSAVE_EPC_MSTATUS
	csrr	t0, mepc
	STORE	t0, 33 * REGBYTES(sp)
	csrr	t0, mstatus	//pointer
	STORE	t0, 32 * REGBYTES(sp)
.endm

.macro portRESTORE_EPC_MSTATUS
	LOAD	t0, 33 * REGBYTES(sp)
	csrw	mepc, t0
		/* Load saved istatus */
	LOAD	t0, 32 * REGBYTES(sp)
	csrw	mstatus, t0
.endm

/* Saves current interrupt program counter (IPC) as task program counter */
.macro portSAVE_IPC_ISTATUS
	csrr	t0, CSR_MIPC
	STORE	t0, 33 * REGBYTES(sp)
	/* Store istatus */
	csrr	 t0, CSR_ISTATUS //pointer
	STORE	 t0, 32 * REGBYTES(sp)
.endm

/* Restore current interrupt program counter (IPC) as task program counter */
.macro portRESTORE_IPC_ISTATUS
	LOAD	t0, 33 * REGBYTES(sp)
	csrw	CSR_MIPC, t0
		/* Load saved istatus */
	LOAD	t0, 32 * REGBYTES(sp)
	csrw	CSR_ISTATUS, t0
.endm


/* Saves current return address (RA) as task program counter */
.macro portSAVE_RA
	LOAD	t0, 1 * REGBYTES(sp)
	STORE	t0, 33 * REGBYTES(sp)

.endm

###############################################
# Disable Interrupt
#
.macro DISABLE_MIE
  	csrc CSR_MSTATUS, MSTATUS_MIE
.endm


###############################################

/* Interrupt entry point */
.global trap_entry
.align 6
trap_entry:
#ifdef CONFIG_RISCV_HW_STACK
	csrc mstack_ctl, 0x3
	fence
#endif
#if defined(__riscv_flen)
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
	csrr t0, CSR_MSTATUS
	li t1, MSTATUS_FS_DIRTY
	and t0,t0,t1
	bne t0, t1, _save_integer_stack1
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
	pushFPREGFILE_Caller
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
_save_integer_stack1:
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
#endif
	/* Check for interrupt */
#ifdef CONFIG_N300
	pushREGFILE_Caller
#else
	pushREGFILE
#endif
	csrr	a0, mcause
    	//Bob: we don't need to check interrupt here because N200 have separated entry to IRQ
	//blt		a0,zero,interrupt

	/* synchronous interrupt*/
	/* pass mcause in a0 */
	/* pass sp in a1 */
	mv a1,sp
	jal ulSynchTrap
	/*  adjust stack pointer back to where it was prior to ulSynchTrap  */
	mv		sp,a0
#ifdef CONFIG_N300
	popREGFILE_Caller
#else
	popREGFILE
#endif
#if defined(__riscv_flen)
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
	csrr t0, CSR_MSTATUS
	li t1, MSTATUS_FS_DIRTY
	and t0,t0,t1
	bne t0, t1, _restore_done1
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
	popFPREGFILE_Caller
	mret
_restore_done1:
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
#endif
	mret

###############################################
###############################################

/* async interrupt, this function is called */
//Bob: Rename this to irq_entry to make it override the weak symbol from BSPs entry.S
//interrupt:
.align 2
#ifndef CONFIG_N200_REVA
.global irq_entry
irq_entry: // -------------> This label will be set to MTVT2 register
  	// Allocate the stack space
#if defined(__riscv_flen)
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
	csrr t0, CSR_MSTATUS
	li t1, MSTATUS_FS_DIRTY
	and t0,t0,t1
	bne t0, t1, _save_integer_stack2
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
	pushFPREGFILE_Caller
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
_save_integer_stack2:
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
#endif
#ifdef CONFIG_N300
	pushREGFILE_Caller
#else
  	pushREGFILE
#endif
	portSAVE_EPC_MSTATUS
	portSAVE_CONTEXT_IRQ
int_loop:             // 3 instructions in pending-interrupt service loop.
  	csrrw ra, CSR_JALMNXTI, ra

	/*have a chance to switch task*/
//	li	a2,40
//	ecall

  	#---- Critical section with interrupts disabled -----------------------
  	DISABLE_MIE # Disable interrupts
	/*ECALL to switch context*/

	portRESTORE_CONTEXT_IRQ
	portRESTORE_EPC_MSTATUS
#ifdef CONFIG_N300
	popREGFILE_Caller
#else
  	popREGFILE
#endif
#if defined(__riscv_flen)
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
	csrr t0, CSR_MSTATUS
	li t1, MSTATUS_FS_DIRTY
	and t0,t0,t1
	bne t0, t1, _restore_done2
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
	popFPREGFILE_Caller
	mret
_restore_done2:
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
#endif
  	mret
#else

/* async interrupt, this function is called */
//Bob: Rename this to irq_entry to make it override the weak symbol from BSP's entry.S
//interrupt:
.global irq_entry
irq_entry:
	pushREGFILE_Caller
	portSAVE_IPC_ISTATUS

call_irq:
//Bob: Claim the IRQ
    li t0, (PIC_CTRL_ADDR + PIC_CLAIM_OFFSET)
    lw a0, 0(t0)
	/* Bob: Interrupt m-time interrupt */
    li t0, PIC_INT_TMR
	beq a0,t0, MTIME_IRQ
    li t0, PIC_INT_SFT
	beq a0,t0, MSIP_IRQ

	// a0 as the function argument
	jal 	handle_irq

	//Complete the IRQ
	// a0 as the return value
	li t0, (PIC_CTRL_ADDR + PIC_CLAIM_OFFSET)
	sw a0, 0(t0)

	// Check if there is pending irq to support interrupt tailing
	li t0, (PIC_CTRL_ADDR + PIC_EIP_OFFSET)// Use t0(x5) as the address register
	lw t0, 0(t0)// Read the value from PIC EIP reg
	bnez t0, call_irq // If the EIP reg is not zero, means there is a pending register

	portRESTORE_IPC_ISTATUS
	popREGFILE_Caller
	mret

//Bob: MTIME_IRQ is special which need to used to switch context, hence need to use special macro
	/* Interrupt is m-time  */
MTIME_IRQ:
        //Bob: We need to save the callee before switching the context
	pushREGFILE_Callee
	portSAVE_CONTEXT_IRQ
    // Bob: change the MEPC to MIPC
	//portSAVE_EPC
	//portSAVE_IPC
    // a0 as the function argument
	jal		vPortSysTickHandler
	jal		COMPLETE

/* Replace yield with generating soft interrupt pending instead
 * of ECALL, which causing IRQ interrupted by task switch.
 */
MSIP_IRQ:
	pushREGFILE_Callee
	portSAVE_CONTEXT_IRQ

	jal	vSoftIRQHandler

COMPLETE:
  //Complete the IRQ
  // a0 as the return value
  li t0, (PIC_CTRL_ADDR + PIC_CLAIM_OFFSET)
  sw a0, 0(t0)

    // Bob: change the MEPC to MIPC
	portRESTORE_CONTEXT_IRQ
	portRESTORE_IPC_ISTATUS
	popREGFILE
	mret
#endif

.align 2
.globl MTIME_HANDLER
MTIME_HANDLER:
#if defined(__riscv_flen)
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
	csrr t0, CSR_MSTATUS
	li t1, MSTATUS_FS_DIRTY
	and t0,t0,t1
	bne t0, t1, _save_integer_stack3
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
	pushFPREGFILE
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
_save_integer_stack3:
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
#endif
  	pushREGFILE
	portSAVE_EPC_MSTATUS
	portSAVE_CONTEXT_IRQ

//	csrs CSR_MSTATUS, MSTATUS_MIE
	jal		vPortSysTickHandler
//	csrc CSR_MSTATUS, MSTATUS_MIE

	portRESTORE_CONTEXT_IRQ
	portRESTORE_EPC_MSTATUS
	popREGFILE
#if defined(__riscv_flen)
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
	csrr t0, CSR_MSTATUS
	li t1, MSTATUS_FS_DIRTY
	and t0,t0,t1
	bne t0, t1, _restore_done3
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
	popFPREGFILE
	mret
_restore_done3:
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
#endif

	mret

#if 1
.align 2
.globl MSIP_HANDLER
MSIP_HANDLER:
#if defined(__riscv_flen)
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
	csrr t0, CSR_MSTATUS
	li t1, MSTATUS_FS_DIRTY
	and t0,t0,t1
	bne t0, t1, _save_integer_stack0
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
	pushFPREGFILE
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
_save_integer_stack0:
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
#endif
	pushREGFILE
	portSAVE_EPC_MSTATUS
	portSAVE_CONTEXT_IRQ

	//csrs CSR_MSTATUS, MSTATUS_MIE
	jal 	vSoftIRQHandler
	//csrc CSR_MSTATUS, MSTATUS_MIE

	portRESTORE_CONTEXT_IRQ
	portRESTORE_EPC_MSTATUS
	popREGFILE
#if defined(__riscv_flen)
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
	csrr t0, CSR_MSTATUS
	li t1, MSTATUS_FS_DIRTY
	and t0,t0,t1
	bne t0, t1, _restore_done0
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
	popFPREGFILE
	mret
_restore_done0:
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
#endif

	mret
#endif

#ifdef CONFIG_AOCPU_BUSRESPERR_DETECTION
.align 4
.globl BUS_RESP_ERR_HANDLER
BUS_RESP_ERR_HANDLER:
	jal 	vBusRespERRHandler
	//never return

	mret
#endif

xPortStartScheduler:
	jal		vPortSetup
	portRESTORE_CONTEXT_EXCP_2
	popREGFILE
	mret


.align 6
vPortYield:
	mv		sp,a0
	portSAVE_CONTEXT_EXCP

	STORE	a1, 33 * REGBYTES(sp)
	jal		vTaskSwitchContext

	portRESTORE_CONTEXT_EXCP
	popREGFILE
#if defined(__riscv_flen)
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
	csrr t0, CSR_MSTATUS
	li t1, MSTATUS_FS_DIRTY
	and t0,t0,t1
	bne t0, t1, _restore_done5
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
	popFPREGFILE
	mret
_restore_done5:
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
#endif

	mret

vPortEndScheduler:
1:
 j 1b



//Bob: we don't need this
//.weak handle_interrupt
//handle_interrupt:
//1:
  j 1b

#ifdef CONFIG_AOCPU_PSO
.global pso_cut_off_power
.global pso_context_save
.align 4
pso_context_save:
#if defined(__riscv_flen)
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
	csrr t0, CSR_MSTATUS
	li t1, MSTATUS_FS_DIRTY
	and t0,t0,t1
	bne t0, t1, _save_integer_stack6
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
	pushFPREGFILE
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
_save_integer_stack6:
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
#endif
	pushREGFILE
	portSAVE_CONTEXT_EXCP

	mv a0,ra
	jal pso_cut_off_power
	//never return
1:
	j 1b

.global pso_context_restore
.align 4
pso_context_restore:
	portRESTORE_CONTEXT_EXCP
	popREGFILE
#if defined(__riscv_flen)
	addi sp, sp, -(2 * REGBYTES)
	STORE t0, 0 * REGBYTES(sp)
	STORE t1, 1 * REGBYTES(sp)
	csrr t0, CSR_MSTATUS
	li t1, MSTATUS_FS_DIRTY
	and t0,t0,t1
	bne t0, t1, _restore_done6
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
	popFPREGFILE
	ret
_restore_done6:
	LOAD t0, 0 * REGBYTES(sp)
	LOAD t1, 1 * REGBYTES(sp)
	addi sp, sp, (2 * REGBYTES)
#endif

	ret
#endif
