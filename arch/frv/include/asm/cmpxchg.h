/* SPDX-License-Identifier: GPL-2.0-or-later */
/* xchg and cmpxchg operation emulation for FR-V
 *
 * For an explanation of how atomic ops work in this arch, see:
 *   Documentation/arch/frv/atomic-ops.txt
 *
 * Copyright (C) 2004 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */
#ifndef _ASM_CMPXCHG_H
#define _ASM_CMPXCHG_H

#include <linux/types.h>
#include <linux/build_bug.h>

/*****************************************************************************/
/*
 * compare and conditionally exchange value with memory
 * - if (*ptr == test) then orig = *ptr; *ptr = new;
 * - if (*ptr != test) then orig = *ptr;
 */
extern u64 __cmpxchg_64(u64 test, u64 new, volatile u64 *v);

static __always_inline u32 __cmpxchg_u32(volatile u32 *ptr, u32 test, u32 new)
{
	u32 orig, tmp;

	asm volatile(
		"0:						\n"
		"	orcc		gr0,gr0,gr0,icc3	\n"
		"	ckeq		icc3,cc7		\n"
		"	ld.p		%M0,%1			\n"
		"	orcr		cc7,cc7,cc3		\n"
		"	sub%I4cc	%1,%4,%2,icc0		\n"
		"	bne		icc0,#0,1f		\n"
		"	cst.p		%3,%M0		,cc3,#1	\n"
		"	corcc		gr29,gr29,gr0	,cc3,#1	\n"
		"	beq		icc3,#0,0b		\n"
		"1:						\n"
		: "+U"(*ptr), "=&r"(orig), "=&r"(tmp)
		: "r"(new), "NPr"(test)
		: "memory", "cc7", "cc3", "icc3", "icc0"
		);

	return orig;
}

/*
 * there are no conditional stores for less than a word that tell whether they
 * have happened, so go for the word that surrounds the bytes
 */
static inline u32 __cmpxchg_small(volatile void *ptr, u32 test, u32 new,
				  int size)
{
	volatile u32 *p = (volatile u32 *)((unsigned long)ptr & ~3UL);
	unsigned int shift = (4 - size - ((unsigned long)ptr & 3)) * 8;
	u32 mask = (size == 1 ? 0xffU : 0xffffU) << shift;
	u32 cur, old;

	do {
		cur = *p;
		old = (cur & mask) >> shift;
		if (old != (test & (mask >> shift)))
			break;
	} while (__cmpxchg_u32(p, cur,
			       (cur & ~mask) | ((new << shift) & mask)) != cur);

	return old;
}

extern void __bad_cmpxchg_size(void);

static __always_inline unsigned long __arch_cmpxchg(volatile void *ptr,
						    unsigned long test,
						    unsigned long new, int size)
{
	switch (size) {
	case 1:
	case 2:
		return __cmpxchg_small(ptr, test, new, size);
	case 4:
		return __cmpxchg_u32(ptr, test, new);
	}
	__bad_cmpxchg_size();
	return test;
}

#define arch_cmpxchg(ptr, o, n)						\
	((__typeof__(*(ptr)))__arch_cmpxchg((ptr), (unsigned long)(o),	\
					    (unsigned long)(n),		\
					    sizeof(*(ptr))))

#define arch_cmpxchg64(ptr, o, n)					\
({									\
	BUILD_BUG_ON(sizeof(*(ptr)) != 8);				\
	(__typeof__(*(ptr)))__cmpxchg_64((u64)(o), (u64)(n),		\
					 (volatile u64 *)(ptr));	\
})

#define arch_cmpxchg_local		arch_cmpxchg
#define arch_cmpxchg64_local		arch_cmpxchg64

/*****************************************************************************/
/*
 * exchange value with memory
 */
extern u64 __xchg_64(u64 i, volatile void *v);

static __always_inline u32 __xchg_u32(volatile u32 *ptr, u32 x)
{
	u32 orig;

	asm volatile("swap%I0 %M0,%1"
		     : "+m"(*ptr), "=r"(orig)
		     : "1"(x)
		     : "memory");

	return orig;
}

static inline u32 __xchg_small(volatile void *ptr, u32 x, int size)
{
	volatile u32 *p = (volatile u32 *)((unsigned long)ptr & ~3UL);
	unsigned int shift = (4 - size - ((unsigned long)ptr & 3)) * 8;
	u32 mask = (size == 1 ? 0xffU : 0xffffU) << shift;
	u32 cur;

	do {
		cur = *p;
	} while (__cmpxchg_u32(p, cur,
			       (cur & ~mask) | ((x << shift) & mask)) != cur);

	return (cur & mask) >> shift;
}

static __always_inline unsigned long __arch_xchg(volatile void *ptr,
						 unsigned long x, int size)
{
	switch (size) {
	case 1:
	case 2:
		return __xchg_small(ptr, x, size);
	case 4:
		return __xchg_u32(ptr, x);
	}
	__bad_cmpxchg_size();
	return x;
}

#define arch_xchg(ptr, x)						\
	((__typeof__(*(ptr)))__arch_xchg((ptr), (unsigned long)(x),	\
					 sizeof(*(ptr))))

#endif /* _ASM_CMPXCHG_H */
