/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Atomic operations that C can't guarantee us.  Useful for
 * resource counting etc.
 *
 * Copyright (C) 2004-2007 Atmel Corporation
 */
#ifndef __ASM_AVR32_ATOMIC_H
#define __ASM_AVR32_ATOMIC_H

#include <linux/types.h>
#include <asm/barrier.h>
#include <asm/cmpxchg.h>

#define arch_atomic_read(v)	READ_ONCE((v)->counter)
#define arch_atomic_set(v, i)	WRITE_ONCE(((v)->counter), (i))

/*
 * There is no SMP version of the CPU, but the operations that return a value
 * have to be compiler barriers.
 */
#define ATOMIC_OP(op, asm_op, asm_con)					\
static __always_inline void arch_atomic_##op(int i, atomic_t *v)	\
{									\
	int result;							\
									\
	asm volatile(							\
		"/* atomic_" #op " */\n"				\
		"1:	ssrf	5\n"					\
		"	ld.w	%0, %1\n"				\
		"	" #asm_op "	%0, %2\n"			\
		"	stcond	%1, %0\n"				\
		"	brne	1b"					\
		: "=&r" (result), "+o" (v->counter)			\
		: #asm_con (i)						\
		: "cc");						\
}

#define ATOMIC_OP_RETURN(op, asm_op, asm_con)				\
static __always_inline int arch_atomic_##op##_return(int i, atomic_t *v)\
{									\
	int result;							\
									\
	asm volatile(							\
		"/* atomic_" #op "_return */\n"				\
		"1:	ssrf	5\n"					\
		"	ld.w	%0, %1\n"				\
		"	" #asm_op "	%0, %2\n"			\
		"	stcond	%1, %0\n"				\
		"	brne	1b"					\
		: "=&r" (result), "+o" (v->counter)			\
		: #asm_con (i)						\
		: "cc", "memory");					\
									\
	return result;							\
}

#define ATOMIC_FETCH_OP(op, asm_op, asm_con)				\
static __always_inline int arch_atomic_fetch_##op(int i, atomic_t *v)	\
{									\
	int result, val;						\
									\
	asm volatile(							\
		"/* atomic_fetch_" #op " */\n"				\
		"1:	ssrf	5\n"					\
		"	ld.w	%0, %2\n"				\
		"	mov	%1, %0\n"				\
		"	" #asm_op "	%1, %3\n"			\
		"	stcond	%2, %1\n"				\
		"	brne	1b"					\
		: "=&r" (result), "=&r" (val), "+o" (v->counter)	\
		: #asm_con (i)						\
		: "cc", "memory");					\
									\
	return result;							\
}

#define ATOMIC_OPS(op, asm_op, asm_con)					\
	ATOMIC_OP(op, asm_op, asm_con)					\
	ATOMIC_FETCH_OP(op, asm_op, asm_con)

ATOMIC_OPS(sub, sub, rKs21)
ATOMIC_OPS(add, add, r)
ATOMIC_OP_RETURN(sub, sub, rKs21)
ATOMIC_OP_RETURN(add, add, r)
ATOMIC_OPS(and, and, r)
ATOMIC_OPS(or, or, r)
ATOMIC_OPS(xor, eor, r)

#undef ATOMIC_OPS
#undef ATOMIC_FETCH_OP
#undef ATOMIC_OP_RETURN
#undef ATOMIC_OP

#define arch_atomic_add_return		arch_atomic_add_return
#define arch_atomic_sub_return		arch_atomic_sub_return
#define arch_atomic_fetch_add		arch_atomic_fetch_add
#define arch_atomic_fetch_sub		arch_atomic_fetch_sub
#define arch_atomic_fetch_and		arch_atomic_fetch_and
#define arch_atomic_fetch_or		arch_atomic_fetch_or
#define arch_atomic_fetch_xor		arch_atomic_fetch_xor

/* "sub" has an immediate form for all of the common constants */
static __always_inline void arch_atomic_inc(atomic_t *v)
{
	arch_atomic_sub(-1, v);
}
#define arch_atomic_inc arch_atomic_inc

static __always_inline int arch_atomic_inc_return(atomic_t *v)
{
	return arch_atomic_sub_return(-1, v);
}
#define arch_atomic_inc_return arch_atomic_inc_return

#endif /*  __ASM_AVR32_ATOMIC_H */
