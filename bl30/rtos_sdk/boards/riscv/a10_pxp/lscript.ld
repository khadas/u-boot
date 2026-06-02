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

PHDRS
{
	text PT_LOAD FLAGS(5);   /* R|X */
	data PT_LOAD FLAGS(6);   /* R|W */
}
MEMORY
{
	ram (rw) : ORIGIN = configMEM_START, LENGTH = configMEM_LEN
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
	} > ram :text
	.data :
	{
		_data = .;
		*(vtable)
		*(.sdata* .data*)
		_edata = .;
	} > ram :data
	.bss :
	{
		_bss = .;
		*(.sbss*)
		*(.gnu.linkonce.sb.*)
		*(.bss .bss.*)
		*(.gnu.linkonce.b.*)
		. = ALIGN(4);
		_ebss = .;
	} > ram :data
	.stack :
	{
		PROVIDE( _stack = . );
		. = ALIGN(4);
		. += __stack_size;
		PROVIDE( _sp = . );
	} >ram :data
}
