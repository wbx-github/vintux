/* SPDX-License-Identifier: GPL-2.0-or-later */
/* cacheflush.h: FRV cache flushing routines
 *
 * Copyright (C) 2004 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */
#ifndef _ASM_CACHEFLUSH_H
#define _ASM_CACHEFLUSH_H

/*
 * physically-indexed cache management
 * - all of them take the end address, not the size, as second argument
 */
extern void frv_dcache_writeback(unsigned long start, unsigned long end);
extern void frv_cache_invalidate(unsigned long start, unsigned long end);
extern void frv_icache_invalidate(unsigned long start, unsigned long end);
extern void frv_cache_wback_inv(unsigned long start, unsigned long end);

static inline void __flush_cache_all(void)
{
	asm volatile("	dcef	@(gr0,gr0),#1	\n"
		     "	icei	@(gr0,gr0),#1	\n"
		     "	membar			\n"
		     : : : "memory"
		     );
}

/* dcache/icache coherency... */
#define flush_icache_range flush_icache_range
static inline void flush_icache_range(unsigned long start, unsigned long end)
{
	frv_cache_wback_inv(start, end);
}

/*
 * permit ptrace to access another process's address space through the icache
 * and the dcache
 */
#define copy_to_user_page(vma, page, vaddr, dst, src, len)	\
do {								\
	memcpy((dst), (src), (len));				\
	flush_icache_range((unsigned long) (dst),		\
			   (unsigned long) (dst) + (len));	\
} while (0)

#include <asm-generic/cacheflush.h>

#endif /* _ASM_CACHEFLUSH_H */
