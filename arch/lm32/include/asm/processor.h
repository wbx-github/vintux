/* SPDX-License-Identifier: GPL-2.0 */
/*
 * (C) Copyright 2007
 *     Theobroma Systems <www.theobroma-systems.com>
 */
#ifndef _ASM_LM32_PROCESSOR_H
#define _ASM_LM32_PROCESSOR_H

#include <asm/ptrace.h>

/* no MMU: user space can be anywhere */
#define TASK_SIZE		(0xffffffffUL)
#define TASK_UNMAPPED_BASE	0

#ifndef __ASSEMBLER__

struct thread_struct {
	unsigned long ksp;		/* kernel stack pointer in __switch_to() */
	unsigned long flat_persistent;	/* see asm/flat.h */
};

#define INIT_THREAD { }

/* the frame of the entry from user mode is at the top of the kernel stack */
#define task_pt_regs(tsk) \
	((struct pt_regs *)(task_stack_page(tsk) + THREAD_SIZE) - 1)
#define KSTK_EIP(tsk)		(task_pt_regs(tsk)->ea)
#define KSTK_ESP(tsk)		(task_pt_regs(tsk)->sp)

void start_thread(struct pt_regs *regs, unsigned long pc, unsigned long sp);

struct task_struct;
unsigned long __get_wchan(struct task_struct *p);

#define on_thread_stack() \
({ \
	unsigned long __sp; \
	asm volatile("mv	%0, sp" : "=r" (__sp)); \
	__sp - (unsigned long)current->stack < THREAD_SIZE; \
})

#define cpu_relax()		barrier()

#endif /* __ASSEMBLER__ */

#endif /* _ASM_LM32_PROCESSOR_H */
