/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Atomic operations that C can't guarantee us.  Useful for
 * resource counting etc.
 *
 * But use these as seldom as possible since they are slower than
 * regular operations.
 *
 * Copyright (C) 2004-2006 Atmel Corporation
 */
#ifndef __ASM_AVR32_CMPXCHG_H
#define __ASM_AVR32_CMPXCHG_H

#include <linux/build_bug.h>
#include <linux/cmpxchg-emu.h>
#include <linux/irqflags.h>
#include <linux/types.h>

static __always_inline u32 __arch_xchg_u32(volatile u32 *m, u32 val)
{
	u32 ret;

	asm volatile("xchg	%[ret], %[p], %[val]"
			: [ret] "=&r"(ret), "+m"(*m)
			: [p] "r"(m), [val] "r"(val)
			: "memory");
	return ret;
}

#define __arch_xchg_small(ptr, x)					\
({									\
	unsigned long __flags;						\
	__typeof__(*(ptr)) __old;					\
									\
	raw_local_irq_save(__flags);					\
	__old = *(ptr);							\
	*(ptr) = (x);							\
	raw_local_irq_restore(__flags);					\
	(unsigned long)__old;						\
})

static __always_inline unsigned long __arch_xchg(unsigned long x,
						 volatile void *ptr, int size)
{
	switch (size) {
	case 1:
		return __arch_xchg_small((volatile u8 *)ptr, x);
	case 2:
		return __arch_xchg_small((volatile u16 *)ptr, x);
	case 4:
		return __arch_xchg_u32(ptr, x);
	}

	BUILD_BUG();
	return x;
}

#define arch_xchg(ptr, x)						\
({									\
	(__typeof__(*(ptr)))__arch_xchg((unsigned long)(x), (ptr),	\
					sizeof(*(ptr)));		\
})

static __always_inline u32 __arch_cmpxchg_u32(volatile u32 *m, u32 old,
					      u32 new)
{
	u32 ret;

	asm volatile(
		"1:	ssrf	5\n"
		"	ld.w	%[ret], %[m]\n"
		"	cp.w	%[ret], %[old]\n"
		"	brne	2f\n"
		"	stcond	%[m], %[new]\n"
		"	brne	1b\n"
		"2:\n"
		: [ret] "=&r"(ret), [m] "+o"(*m)
		: [old] "Ks21r"(old), [new] "r"(new)
		: "memory", "cc");
	return ret;
}

static __always_inline unsigned long __arch_cmpxchg(volatile void *ptr,
						    unsigned long old,
						    unsigned long new, int size)
{
	switch (size) {
	case 1:
		return cmpxchg_emu_u8(ptr, old, new);
	case 4:
		return __arch_cmpxchg_u32(ptr, old, new);
	}

	BUILD_BUG();
	return old;
}

#define arch_cmpxchg(ptr, old, new)					\
({									\
	(__typeof__(*(ptr)))__arch_cmpxchg((ptr),			\
					   (unsigned long)(old),	\
					   (unsigned long)(new),	\
					   sizeof(*(ptr)));		\
})

#include <asm-generic/cmpxchg-local.h>

#define arch_cmpxchg_local(ptr, old, new)				\
({									\
	(__typeof__(*(ptr)))__generic_cmpxchg_local((ptr),		\
						    (unsigned long)(old),\
						    (unsigned long)(new),\
						    sizeof(*(ptr)));	\
})

#define arch_cmpxchg64_local(ptr, o, n)					\
	__generic_cmpxchg64_local((ptr), (o), (n))
#define arch_cmpxchg64(ptr, o, n)					\
	arch_cmpxchg64_local((ptr), (o), (n))

#endif /* __ASM_AVR32_CMPXCHG_H */
