/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * AVR32 system call table
 *
 * Copyright (C) 2004-2006 Atmel Corporation
 */
#define __SYSCALL(nr, entry)	.long entry

	.section .rodata,"a",@progbits
	.type	sys_call_table,@object
	.global	sys_call_table
	.align	2
sys_call_table:
#include <asm/syscall_table_32.h>
	.size	sys_call_table, . - sys_call_table
