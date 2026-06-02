/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "lscript.h"

OUTPUT_FORMAT("elf32-littleriscv", "elf32-littleriscv",
	      "elf32-littleriscv")
OUTPUT_ARCH("riscv")
ENTRY( _start )
MEMORY
{
	ram (rw) : ORIGIN = configMEM_START, LENGTH = configMEM_LEN
	dma_buffer (rw) : ORIGIN = configDMA_BUFFER_START, LENGTH = configDMA_BUFFER_LEN
	lowpower_ram (rw) : ORIGIN = configTextRam, LENGTH = configTextRamLEN
}
SECTIONS
{
	__stack_size = DEFINED(__stack_size) ? __stack_size : 1K;
	.text :
	{
		. = ALIGN(4);
		PROVIDE( _text = . );
		*(.init)
		*(.text* .rodata*)
		. = ALIGN(0x400);
		PROVIDE( _etext = . );
		*(.vtable)
	} > ram
	.data :
	{
		_data = .;
		*(vtable)
		*(.sdata* .data*)
		_edata = .;
	} > ram
	.bss :
	{
		_bss = .;
		*(.sbss*)
		*(.gnu.linkonce.sb.*)
		*(.bss .bss.*)
		*(.gnu.linkonce.b.*)
		. = ALIGN(4);
		_ebss = .;
	} > ram
	.stack :
	{
		PROVIDE( _stack = . );
		. = ALIGN(4);
		. += __stack_size;
		PROVIDE( _sp = . );
	} >ram

	 .lowpower_ram :
	 {
		 . = ALIGN(4);
		 PROVIDE( _lowpower_ram_start = . );
		 *(.lowpower_ram)
		 *(.lowpower_ram.*)
		 . = ALIGN(4);
		 PROVIDE( _lowpower_ram_end = . );
	} > lowpower_ram AT> ram

	PROVIDE( _lowpower_ram_load_start = LOADADDR(.lowpower_ram) );

	.dma_buffer :
	{
		_dma_buffer = .;
		*(.dma_buffer*)
	} > dma_buffer
}
