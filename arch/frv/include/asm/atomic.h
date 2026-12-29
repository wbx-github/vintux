/* SPDX-License-Identifier: GPL-2.0-or-later */
/* atomic.h: atomic operation emulation for FR-V
 *
 * For an explanation of how atomic ops work in this arch, see:
 *   Documentation/arch/frv/atomic-ops.txt
 *
 * Copyright (C) 2004 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */
#ifndef _ASM_ATOMIC_H
#define _ASM_ATOMIC_H

#include <linux/types.h>
#include <asm/cmpxchg.h>
#include <asm/barrier.h>

#ifdef CONFIG_SMP
#error not SMP safe
#endif

/*
 * Atomic operations that C can't guarantee us.  Useful for
 * resource counting etc..
 *
 * We do not have SMP systems, so we don't have to deal with that.
 */
#define arch_atomic_read(v)	READ_ONCE((v)->counter)
#define arch_atomic_set(v, i)	WRITE_ONCE(((v)->counter), (i))

/*
 * Note on the 64 bit inline asm variants...
 *
 * CSTD is a conditional instruction and needs a constrained memory reference.
 * Normally 'U' provides the correct constraints for conditional instructions
 * and this is used for the 32 bit version, however 'U' does not appear to work
 * for 64 bit values (gcc-4.9)
 *
 * The exact constraint is that conditional instructions cannot deal with an
 * immediate displacement in the memory reference, so what we do is we read the
 * address through a volatile cast into a local variable in order to insure we
 * _have_ to compute the correct address without displacement. This allows us
 * to use the regular 'm' for the memory address.
 *
 * Furthermore, the %Ln operand, which prints the low word register (r+1),
 * really only works for registers, this means we cannot allow immediate values
 * for the 64 bit versions -- like we do for the 32 bit ones.
 */
typedef struct {
	s64 __aligned(8) counter;
} atomic64_t;

#define ATOMIC64_INIT(i)	{ (i) }

static inline s64 arch_atomic64_read(const atomic64_t *v)
{
	s64 counter;

	asm volatile("ldd%I1 %M1,%0"
		     : "=e"(counter)
		     : "m"(v->counter));

	return counter;
}

static inline void arch_atomic64_set(atomic64_t *v, s64 i)
{
	asm volatile("std%I0 %1,%M0"
		     : "=m"(v->counter)
		     : "e"(i));
}

/*
 * OLD is the value that was in memory, NEW the one that has been put there.
 */
#define __FRV_ATOMIC_OP(op, i, v, old, new)				\
	asm volatile(							\
		"0:						\n"	\
		"	orcc		gr0,gr0,gr0,icc3	\n"	\
		"	ckeq		icc3,cc7		\n"	\
		"	ld.p		%M0,%1			\n"	\
		"	orcr		cc7,cc7,cc3		\n"	\
		"	"#op"%I3	%1,%3,%2		\n"	\
		"	cst.p		%2,%M0		,cc3,#1	\n"	\
		"	corcc		gr29,gr29,gr0	,cc3,#1	\n"	\
		"	beq		icc3,#0,0b		\n"	\
		: "+U"((v)->counter), "=&r"(old), "=&r"(new)		\
		: "NPr"(i)						\
		: "memory", "cc7", "cc3", "icc3"			\
		)

#define ATOMIC_FETCH_OP(op)						\
static inline int arch_atomic_fetch_##op(int i, atomic_t *v)		\
{									\
	int old, new;							\
									\
	__FRV_ATOMIC_OP(op, i, v, old, new);				\
	return old;							\
}

#define ATOMIC_OP(op)							\
static inline void arch_atomic_##op(int i, atomic_t *v)			\
{									\
	arch_atomic_fetch_##op(i, v);					\
}

#define ATOMIC_OP_RETURN(op)						\
static inline int arch_atomic_##op##_return(int i, atomic_t *v)		\
{									\
	int old, new;							\
									\
	__FRV_ATOMIC_OP(op, i, v, old, new);				\
	return new;							\
}

/*
 * LO and HI do the halves of the operation: %1 is the old value, %2 the new
 * one and %3 the operand.
 */
#define __FRV_ATOMIC64_OP(lo, hi, i, v, old, new)			\
do {									\
	s64 *__p = &(v)->counter;					\
	s64 *__v = READ_ONCE(__p);					\
									\
	asm volatile(							\
		"0:						\n"	\
		"	orcc		gr0,gr0,gr0,icc3	\n"	\
		"	ckeq		icc3,cc7		\n"	\
		"	ldd.p		%M0,%1			\n"	\
		"	orcr		cc7,cc7,cc3		\n"	\
		"	" lo "					\n"	\
		"	" hi "					\n"	\
		"	cstd.p		%2,%M0		,cc3,#1	\n"	\
		"	corcc		gr29,gr29,gr0	,cc3,#1	\n"	\
		"	beq		icc3,#0,0b		\n"	\
		: "+m"(*__v), "=&e"(old), "=&e"(new)			\
		: "e"(i)						\
		: "memory", "cc7", "cc3", "icc0", "icc3"		\
		);							\
} while (0)

#define ATOMIC64_FETCH_OP(op, lo, hi)					\
static inline s64 arch_atomic64_fetch_##op(s64 i, atomic64_t *v)	\
{									\
	s64 old, new;							\
									\
	__FRV_ATOMIC64_OP(lo, hi, i, v, old, new);			\
	return old;							\
}									\
static inline void arch_atomic64_##op(s64 i, atomic64_t *v)		\
{									\
	arch_atomic64_fetch_##op(i, v);					\
}

#define ATOMIC64_OP_RETURN(op, lo, hi)					\
static inline s64 arch_atomic64_##op##_return(s64 i, atomic64_t *v)	\
{									\
	s64 old, new;							\
									\
	__FRV_ATOMIC64_OP(lo, hi, i, v, old, new);			\
	return new;							\
}

#define ATOMIC_OPS(op)							\
	ATOMIC_FETCH_OP(op)						\
	ATOMIC_OP(op)

ATOMIC_OPS(add)
ATOMIC_OPS(sub)
ATOMIC_OPS(and)
ATOMIC_OPS(or)
ATOMIC_OPS(xor)
ATOMIC_OP_RETURN(add)
ATOMIC_OP_RETURN(sub)

/* the carry has to get from the low to the high half */
#define __ADD_LO	"addcc	%L1,%L3,%L2,icc0"
#define __ADD_HI	"addx	%1,%3,%2,icc0"
#define __SUB_LO	"subcc	%L1,%L3,%L2,icc0"
#define __SUB_HI	"subx	%1,%3,%2,icc0"

ATOMIC64_FETCH_OP(add, __ADD_LO, __ADD_HI)
ATOMIC64_FETCH_OP(sub, __SUB_LO, __SUB_HI)
ATOMIC64_FETCH_OP(and, "and	%L1,%L3,%L2", "and	%1,%3,%2")
ATOMIC64_FETCH_OP(or, "or	%L1,%L3,%L2", "or	%1,%3,%2")
ATOMIC64_FETCH_OP(xor, "xor	%L1,%L3,%L2", "xor	%1,%3,%2")
ATOMIC64_OP_RETURN(add, __ADD_LO, __ADD_HI)
ATOMIC64_OP_RETURN(sub, __SUB_LO, __SUB_HI)

#undef __ADD_LO
#undef __ADD_HI
#undef __SUB_LO
#undef __SUB_HI
#undef ATOMIC_OPS
#undef ATOMIC_OP
#undef ATOMIC_FETCH_OP
#undef ATOMIC_OP_RETURN
#undef ATOMIC64_FETCH_OP
#undef ATOMIC64_OP_RETURN

#define arch_atomic64_cmpxchg(v, o, n)	\
	((s64)__cmpxchg_64((o), (n), (volatile u64 *)&(v)->counter))
#define arch_atomic64_xchg(v, n)	((s64)__xchg_64((n), &(v)->counter))

#define arch_atomic_fetch_add		arch_atomic_fetch_add
#define arch_atomic_fetch_sub		arch_atomic_fetch_sub
#define arch_atomic_fetch_and		arch_atomic_fetch_and
#define arch_atomic_fetch_or		arch_atomic_fetch_or
#define arch_atomic_fetch_xor		arch_atomic_fetch_xor
#define arch_atomic_add_return		arch_atomic_add_return
#define arch_atomic_sub_return		arch_atomic_sub_return
#define arch_atomic64_fetch_add		arch_atomic64_fetch_add
#define arch_atomic64_fetch_sub		arch_atomic64_fetch_sub
#define arch_atomic64_fetch_and		arch_atomic64_fetch_and
#define arch_atomic64_fetch_or		arch_atomic64_fetch_or
#define arch_atomic64_fetch_xor		arch_atomic64_fetch_xor
#define arch_atomic64_add_return	arch_atomic64_add_return
#define arch_atomic64_sub_return	arch_atomic64_sub_return

#endif /* _ASM_ATOMIC_H */
