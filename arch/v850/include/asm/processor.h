/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_PROCESSOR_H
#define _ASM_V850_PROCESSOR_H

/*
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#include <linux/compiler.h>
#include <asm/current.h>
#include <asm/ptrace.h>

#define TASK_SIZE		0xFFFFFFFFUL
#define TASK_UNMAPPED_BASE	0
#define STACK_TOP		TASK_SIZE
#define STACK_TOP_MAX		STACK_TOP

#ifndef __ASSEMBLER__

struct task_struct;

struct thread_struct {
	unsigned long	ksp;	/* kernel stack pointer */
};

#define INIT_THREAD {						\
	.ksp = sizeof(init_stack) + (unsigned long)init_stack,	\
}

/* Do necessary setup to start up a newly executed thread. */
static inline void start_thread(struct pt_regs *regs, unsigned long pc,
				unsigned long usp)
{
	regs->pc = pc;
	regs->psw = 0;
	regs->gpr[GPR_SP] = usp;
	regs->kernel_mode = 0;
}

unsigned long __get_wchan(struct task_struct *p);

#define KSTK_EIP(task)	(task_pt_regs(task)->pc)
#define KSTK_ESP(task)	(task_pt_regs(task)->gpr[GPR_SP])

#define cpu_relax()	barrier()

#endif /* !__ASSEMBLER__ */

#endif /* _ASM_V850_PROCESSOR_H */
