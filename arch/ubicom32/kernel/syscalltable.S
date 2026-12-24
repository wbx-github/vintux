/* SPDX-License-Identifier: GPL-2.0 */
#include <linux/linkage.h>
#include <linux/sys.h>

#define __SYSCALL(nr, entry)	.long entry

	.section .rodata, "a"
	.align	2
	.global	sys_call_table
sys_call_table:
#include <asm/syscall_table.h>
#undef __SYSCALL
