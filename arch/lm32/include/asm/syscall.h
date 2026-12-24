/* SPDX-License-Identifier: GPL-2.0 */
/* See asm-generic/syscall.h for descriptions of what we must do here. */
#ifndef _ASM_LM32_SYSCALL_H
#define _ASM_LM32_SYSCALL_H

#include <uapi/linux/audit.h>
#include <linux/elf-em.h>
#include <linux/err.h>
#include <linux/sched.h>
#include <asm/elf.h>
#include <asm/ptrace.h>

/* r8 has the number, r1 ... r6 the arguments and r1 the result */
typedef long (*syscall_fn_t)(unsigned long, unsigned long, unsigned long,
			     unsigned long, unsigned long, unsigned long);
extern void * const sys_call_table[];

static inline int syscall_get_nr(struct task_struct *task,
				 struct pt_regs *regs)
{
	return regs->r8;
}

static inline void syscall_set_nr(struct task_struct *task,
				  struct pt_regs *regs, int nr)
{
	regs->r8 = nr;
}

static inline void syscall_rollback(struct task_struct *task,
				    struct pt_regs *regs)
{
	regs->r1 = regs->orig_r1;
}

static inline long syscall_get_error(struct task_struct *task,
				     struct pt_regs *regs)
{
	return IS_ERR_VALUE(regs->r1) ? regs->r1 : 0;
}

static inline long syscall_get_return_value(struct task_struct *task,
					    struct pt_regs *regs)
{
	return regs->r1;
}

static inline void syscall_set_return_value(struct task_struct *task,
					    struct pt_regs *regs,
					    int error, long val)
{
	regs->r1 = (long)error ?: val;
}

static inline void syscall_get_arguments(struct task_struct *task,
					 struct pt_regs *regs,
					 unsigned long *args)
{
	args[0] = regs->orig_r1;
	args[1] = regs->r2;
	args[2] = regs->r3;
	args[3] = regs->r4;
	args[4] = regs->r5;
	args[5] = regs->r6;
}

static inline void syscall_set_arguments(struct task_struct *task,
					 struct pt_regs *regs,
					 const unsigned long *args)
{
	regs->orig_r1 = args[0];
	regs->r2 = args[1];
	regs->r3 = args[2];
	regs->r4 = args[3];
	regs->r5 = args[4];
	regs->r6 = args[5];
}

static inline int syscall_get_arch(struct task_struct *task)
{
	return EM_LM32;
}

static inline bool arch_syscall_is_vdso_sigreturn(struct pt_regs *regs)
{
	return false;
}

#endif /* _ASM_LM32_SYSCALL_H */
