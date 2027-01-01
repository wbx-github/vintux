/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __ASM_METAG_CMPXCHG_H
#define __ASM_METAG_CMPXCHG_H

#include <linux/bits.h>
#include <linux/compiler.h>
#include <linux/types.h>
#include <asm/barrier.h>

#if defined(CONFIG_METAG_ATOMICITY_IRQSOFF)
#include <asm/cmpxchg_irq.h>
#elif defined(CONFIG_METAG_ATOMICITY_LOCK1)
#include <asm/cmpxchg_lock1.h>
#elif defined(CONFIG_METAG_ATOMICITY_LNKGET)
#include <asm/cmpxchg_lnkget.h>
#endif

/*
 * There are no atomic instructions for quantities smaller than a word, so work
 * on the word which contains them.
 */
static inline unsigned long __cmpxchg_small(volatile void *ptr,
					    unsigned long old,
					    unsigned long new, int size)
{
	unsigned int off = (unsigned long)ptr & 3;
	volatile int *p = (volatile int *)((unsigned long)ptr & ~3UL);
	u32 mask = GENMASK(size * 8 - 1, 0) << (off * 8);
	u32 old32, new32, load32 = READ_ONCE(*p);

	old = (old << (off * 8)) & mask;
	new = (new << (off * 8)) & mask;

	do {
		if ((load32 & mask) != old)
			break;
		old32 = load32;
		new32 = (load32 & ~mask) | new;
		load32 = __cmpxchg_u32(p, old32, new32);
	} while (load32 != old32);

	return (load32 & mask) >> (off * 8);
}

static inline unsigned long __xchg_small(volatile void *ptr, unsigned long x,
					 int size)
{
	unsigned int off = (unsigned long)ptr & 3;
	volatile int *p = (volatile int *)((unsigned long)ptr & ~3UL);
	u32 mask = GENMASK(size * 8 - 1, 0) << (off * 8);
	u32 old32, load32 = READ_ONCE(*p);

	x = (x << (off * 8)) & mask;

	do {
		old32 = load32;
		load32 = __cmpxchg_u32(p, old32, (old32 & ~mask) | x);
	} while (load32 != old32);

	return (old32 & mask) >> (off * 8);
}

/* This function doesn't exist, so you'll get a linker error
 * if something tries to do an invalid xchg(). */
extern void __xchg_called_with_bad_pointer(void);

static __always_inline unsigned long __xchg(volatile void *ptr,
					    unsigned long x, int size)
{
	switch (size) {
	case 1:
	case 2:
		return __xchg_small(ptr, x, size);
	case 4:
		return xchg_u32(ptr, x);
	}
	__xchg_called_with_bad_pointer();
	return x;
}

#define arch_xchg(ptr, x)						\
	((__typeof__(*(ptr)))__xchg((ptr), (unsigned long)(x), sizeof(*(ptr))))

/* This function doesn't exist, so you'll get a linker error
 * if something tries to do an invalid cmpxchg(). */
extern void __cmpxchg_called_with_bad_pointer(void);

static __always_inline unsigned long __cmpxchg(volatile void *ptr,
					       unsigned long old,
					       unsigned long new, int size)
{
	switch (size) {
	case 1:
	case 2:
		return __cmpxchg_small(ptr, old, new, size);
	case 4:
		return __cmpxchg_u32(ptr, old, new);
	}
	__cmpxchg_called_with_bad_pointer();
	return old;
}

#define arch_cmpxchg(ptr, o, n)						\
	({								\
		__typeof__(*(ptr)) _o_ = (o);				\
		__typeof__(*(ptr)) _n_ = (n);				\
		(__typeof__(*(ptr))) __cmpxchg((ptr), (unsigned long)_o_, \
					       (unsigned long)_n_,	\
					       sizeof(*(ptr)));		\
	})

#define arch_cmpxchg_local	arch_cmpxchg

#endif /* __ASM_METAG_CMPXCHG_H */
