/* SPDX-License-Identifier: GPL-2.0-or-later */
/* processor.h: FRV processor definitions
 *
 * Copyright (C) 2003 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */
#ifndef _ASM_PROCESSOR_H
#define _ASM_PROCESSOR_H

#include <linux/const.h>

#define TASK_SIZE		_AC(0xffffffff, UL)
#define STACK_TOP		TASK_SIZE
#define STACK_TOP_MAX		STACK_TOP

/* base of area at which unspecified mmaps will start, not used without MMU */
#define TASK_UNMAPPED_BASE	0

#ifndef __ASSEMBLER__

#include <linux/compiler.h>
#include <linux/linkage.h>
#include <asm/registers.h>
#include <asm/ptrace.h>
#include <asm/current.h>
#include <asm/cache.h>

/* Forward declaration, a strange C thing */
struct task_struct;

struct thread_struct {
	struct pt_regs		*frame;		/* [GR28] exception frame ptr for this thread */
	struct task_struct	*curr;		/* [GR29] current pointer for this thread */
	unsigned long		sp;		/* [GR1 ] kernel stack pointer */
	unsigned long		fp;		/* [GR2 ] kernel frame pointer */
	unsigned long		lr;		/* link register */
	unsigned long		pc;		/* program counter */
	unsigned long		gr[12];		/* [GR16-GR27] */

	union {
		struct pt_regs		*frame0;	/* top (user) stack frame */
		struct user_context	*user;		/* userspace context */
	};
} __aligned(8);

extern struct pt_regs *__kernel_frame0_ptr;
extern struct task_struct *__kernel_current_task;

#define INIT_THREAD_FRAME0						\
	((struct pt_regs *)						\
	 (sizeof(init_stack) + (unsigned long) init_stack -		\
	  sizeof(struct frv_frame0)))

#define INIT_THREAD {							\
	.frame	= INIT_THREAD_FRAME0,					\
	.curr	= &init_task,						\
	.frame0	= INIT_THREAD_FRAME0,					\
}

/*
 * do necessary setup to start up a newly executed thread.
 */
#define start_thread(_regs, _pc, _usp)			\
do {							\
	(_regs)->pc	= (_pc);			\
	(_regs)->psr	&= ~PSR_S;			\
	(_regs)->sp	= (_usp);			\
} while (0)

extern asmlinkage void save_user_regs(struct user_context *target);
extern asmlinkage void *restore_user_regs(const struct user_context *target, ...);

extern unsigned long __get_wchan(struct task_struct *p);

#define	KSTK_EIP(tsk)	((tsk)->thread.frame0->pc)
#define	KSTK_ESP(tsk)	((tsk)->thread.frame0->sp)

#define cpu_relax() barrier()

/* data cache prefetch */
#define ARCH_HAS_PREFETCH
static inline void prefetch(const void *x)
{
	asm volatile("dcpl %0,gr0,#0" : : "r"(x));
}

#endif /* __ASSEMBLER__ */
#endif /* _ASM_PROCESSOR_H */
