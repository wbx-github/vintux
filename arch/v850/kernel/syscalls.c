// SPDX-License-Identifier: GPL-2.0
/*
 * Various system-call definitions not defined in machine-independent code
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#include <linux/mm.h>
#include <linux/signal.h>
#include <linux/syscalls.h>
#include <linux/unistd.h>

#include <asm/syscall.h>
#include <asm/syscalls.h>

/* the offset is in bytes */
SYSCALL_DEFINE6(mmap, unsigned long, addr, unsigned long, len,
		unsigned long, prot, unsigned long, flags,
		unsigned long, fd, unsigned long, offset)
{
	if (offset & ~PAGE_MASK)
		return -EINVAL;

	return ksys_mmap_pgoff(addr, len, prot, flags, fd,
			       offset >> PAGE_SHIFT);
}

#define sys_mmap2 sys_mmap_pgoff

#define __SYSCALL(nr, call) [nr] = (call),
#define __SYSCALL_NORETURN(nr, call) __SYSCALL(nr, call)
void * const sys_call_table[__NR_syscalls] = {
	[0 ... __NR_syscalls - 1] = sys_ni_syscall,
#include <asm/syscall_table_32.h>
};
