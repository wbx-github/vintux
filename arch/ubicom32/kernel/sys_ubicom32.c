// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/kernel/sys_ubicom32.c
 *   Ubicom32 architecture system call support implementation.
 *
 * (C) Copyright 2009, Ubicom, Inc.
 *
 * This file is part of the Ubicom32 Linux Kernel Port.
 *
 * The Ubicom32 Linux Kernel Port is free software: you can redistribute
 * it and/or modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, either version 2 of the
 * License, or (at your option) any later version.
 *
 * The Ubicom32 Linux Kernel Port is distributed in the hope that it
 * will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See
 * the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with the Ubicom32 Linux Kernel Port.  If not,
 * see <http://www.gnu.org/licenses/>.
 *
 * Ubicom32 implementation derived from (with many thanks):
 *   arch/m68knommu
 *   arch/blackfin
 *   arch/parisc
 *
 * This file contains various random system calls that
 * have a non-standard calling sequence on the Linux/ubicom32
 * platform.
 */

#include <linux/mm.h>
#include <linux/syscalls.h>

#include <asm/cacheflush.h>
#include <asm/syscalls.h>

/* The unit of the offset is always 4096 bytes. */
asmlinkage long sys_mmap2(unsigned long addr, unsigned long len,
			  unsigned long prot, unsigned long flags,
			  unsigned long fd, unsigned long pgoff)
{
	if (pgoff & ((1 << (PAGE_SHIFT - 12)) - 1))
		return -EINVAL;

	return ksys_mmap_pgoff(addr, len, prot, flags, fd,
			       pgoff >> (PAGE_SHIFT - 12));
}

asmlinkage long sys_cacheflush(unsigned long addr, int scope, int cache,
			       unsigned long len)
{
	flush_cache_all();
	return 0;
}

/* Different ports of Linux have different page sizes, so the call is needed. */
asmlinkage long sys_getpagesize(void)
{
	return PAGE_SIZE;
}
