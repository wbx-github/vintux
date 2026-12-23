// SPDX-License-Identifier: GPL-2.0
/*
 * System calls that need a wrapper on CRIS.
 */

#include <linux/syscalls.h>
#include <asm/traps.h>

asmlinkage long
sys_mmap2(unsigned long addr, unsigned long len, unsigned long prot,
	  unsigned long flags, unsigned long fd, unsigned long pgoff)
{
	/* pgoff is in units of the (8 KB) page size, not 4 KB */
	return ksys_mmap_pgoff(addr, len, prot, flags, fd, pgoff);
}
