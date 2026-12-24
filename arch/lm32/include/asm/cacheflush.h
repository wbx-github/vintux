/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_LM32_CACHEFLUSH_H
#define _ASM_LM32_CACHEFLUSH_H

/*
 * The data cache is write through, so new code only needs the instruction
 * cache invalidated.  This can only be done for the whole cache.
 */
static inline void __flush_icache_all(void)
{
	asm volatile(
		"nop\n\t"
		"nop\n\t"
		"nop\n\t"
		"nop\n\t"
		"wcsr	ICC, r0\n\t"
		"nop\n\t"
		"nop\n\t"
		"nop\n\t"
		"nop\n"
		: : : "memory");
}

#define flush_icache_range flush_icache_range
static inline void flush_icache_range(unsigned long start, unsigned long end)
{
	__flush_icache_all();
}

#define flush_icache_user_page flush_icache_user_page
struct vm_area_struct;
struct page;
static inline void flush_icache_user_page(struct vm_area_struct *vma,
					  struct page *page,
					  unsigned long addr, int len)
{
	__flush_icache_all();
}

#include <asm-generic/cacheflush.h>

#endif /* _ASM_LM32_CACHEFLUSH_H */
