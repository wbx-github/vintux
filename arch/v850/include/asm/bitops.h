/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_BITOPS_H
#define _ASM_V850_BITOPS_H

/*
 * Bit operations
 *
 *  Copyright (C) 2001,02,03,04,05  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03,04,05  Miles Bader <miles@gnu.org>
 */

#ifndef _LINUX_BITOPS_H
#error only <linux/bitops.h> can be included directly
#endif

#include <linux/compiler.h>
#include <linux/irqflags.h>
#include <asm/barrier.h>

/*
 * set1, clr1 and not1 change a bit of a byte in the memory, and can not be
 * interrupted. They use the lower 3 bits of the register for the number of
 * the bit.
 */
#define V850_BITOP(name, op)						\
static __always_inline void						\
arch_##name(unsigned int nr, volatile unsigned long *addr)		\
{									\
	__asm__ __volatile__(op " %0, [%1]"				\
			     : : "r" (nr),				\
			       "r" ((volatile char *)addr + (nr >> 3))	\
			     : "cc", "memory");				\
}

V850_BITOP(set_bit, "set1")
V850_BITOP(clear_bit, "clr1")
V850_BITOP(change_bit, "not1")

#undef V850_BITOP

/* These instructions set Z if the bit was 0 before. */
#define V850_TEST_BITOP(name, op)					\
static __always_inline int						\
arch_##name(unsigned int nr, volatile unsigned long *addr)		\
{									\
	int res;							\
									\
	__asm__ __volatile__(op " %1, [%2]; setf nz, %0"		\
			     : "=r" (res)				\
			     : "r" (nr),				\
			       "r" ((volatile char *)addr + (nr >> 3))	\
			     : "cc", "memory");				\
	return res;							\
}

V850_TEST_BITOP(test_and_set_bit, "set1")
V850_TEST_BITOP(test_and_clear_bit, "clr1")
V850_TEST_BITOP(test_and_change_bit, "not1")

#undef V850_TEST_BITOP

#include <asm-generic/bitops/__ffs.h>
#include <asm-generic/bitops/ffz.h>
#include <asm-generic/bitops/fls.h>
#include <asm-generic/bitops/__fls.h>
#include <asm-generic/bitops/fls64.h>
#include <asm-generic/bitops/ffs.h>
#include <asm-generic/bitops/sched.h>
#include <asm-generic/bitops/hweight.h>
#include <asm-generic/bitops/instrumented-atomic.h>
#include <asm-generic/bitops/lock.h>
#include <asm-generic/bitops/non-atomic.h>
#include <asm-generic/bitops/le.h>
#include <asm-generic/bitops/ext2-atomic.h>

#endif /* _ASM_V850_BITOPS_H */
