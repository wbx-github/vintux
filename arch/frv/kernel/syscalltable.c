// SPDX-License-Identifier: GPL-2.0
#include <linux/linkage.h>
#include <linux/syscalls.h>
#include <linux/unistd.h>

#include <asm/syscalls.h>

#define __SYSCALL(nr, call)	[nr] = (call),

const void * const sys_call_table[__NR_syscalls] = {
	[0 ... __NR_syscalls - 1] = sys_ni_syscall,
#include <asm/syscall_table_32.h>
};
