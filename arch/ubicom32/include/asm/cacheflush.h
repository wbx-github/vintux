/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * arch/ubicom32/include/asm/cacheflush.h
 *   Cache flushing definitions for Ubicom32 architecture.
 *
 * (C) Copyright 2009, Ubicom, Inc.
 * (C) Copyright 2000-2004, Greg Ungerer <gerg@snapgear.com>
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
 */
#ifndef _ASM_UBICOM32_CACHEFLUSH_H
#define _ASM_UBICOM32_CACHEFLUSH_H

#include <linux/mm.h>

#include <asm/page.h>
#include <asm/cachectl.h>

/*
 * mem_cache_invalidate_all()
 *	Reset a specific cache using the cache control registers.
 */
static inline void mem_cache_invalidate_all(unsigned long cc)
{
	if (cc == DCCR_BASE)
		UBICOM32_LOCK(DCCR_LOCK_BIT);
	else
		UBICOM32_LOCK(ICCR_LOCK_BIT);

	asm volatile (
	"	bset	"__stringify(CCR_CTRL)"(%0), "__stringify(CCR_CTRL)"(%0), #"__stringify(CCR_CTRL_RESET)"	\n\t"
	"	nop									\n\t"
	"	bclr	"__stringify(CCR_CTRL)"(%0), "__stringify(CCR_CTRL)"(%0), #"__stringify(CCR_CTRL_RESET)"	\n\t"
	"	pipe_flush 0								\n\t"
		:
		: "a" (cc)
		: "cc"
	);

	if (cc == DCCR_BASE)
		UBICOM32_UNLOCK(DCCR_LOCK_BIT);
	else
		UBICOM32_UNLOCK(ICCR_LOCK_BIT);

}

/*
 * __flush_cache_call()
 *	purge both the I & D caches.
 */
static inline void __flush_cache_all(void)
{
	/*
	 * Purge Icache
	 */
	mem_cache_invalidate_all(ICCR_BASE);

	/*
	 * Purge Dcache
	 */
	mem_cache_invalidate_all(DCCR_BASE);
}

#define flush_cache_all()			__flush_cache_all()

/* write back and invalidate */
#define flush_dcache_range(start, end)					\
	mem_d_cache_isa_flush_invalidate((start), (end))

/*
 * The caches use physical addresses and do not snoop each other.  Addresses of
 * the vmalloc space (modules) are translated page by page.
 */
extern void flush_icache_range(unsigned long start, unsigned long end);
#define flush_icache_range flush_icache_range

extern void flush_icache_pages(struct vm_area_struct *vma, struct page *page,
			       unsigned int nr);
#define flush_icache_pages flush_icache_pages

#define copy_to_user_page(vma, page, vaddr, dst, src, len)		\
do {									\
	memcpy(dst, src, len);						\
	if ((vma)->vm_flags & VM_EXEC)					\
		flush_icache_pages(vma, page, 1);			\
} while (0)

#include <asm-generic/cacheflush.h>

#endif /* _ASM_UBICOM32_CACHEFLUSH_H */
