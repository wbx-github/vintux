/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_CRIS_SYSCALL_H
#define _ASM_CRIS_SYSCALL_H

#include <uapi/linux/audit.h>
#include <linux/err.h>
#include <linux/sched.h>

/*
 * The syscall number is in r9, the arguments in r10-r13, mof and srp.  r10
 * also takes the return value, its original value is in orig_r10.
 */
static inline int
syscall_get_nr(struct task_struct *task, struct pt_regs *regs)
{
	return regs->r9;
}

static inline void
syscall_set_nr(struct task_struct *task, struct pt_regs *regs, int nr)
{
	regs->r9 = nr;
}

static inline void
syscall_rollback(struct task_struct *task, struct pt_regs *regs)
{
	regs->r10 = regs->orig_r10;
}

static inline long
syscall_get_error(struct task_struct *task, struct pt_regs *regs)
{
	return IS_ERR_VALUE(regs->r10) ? regs->r10 : 0;
}

static inline long
syscall_get_return_value(struct task_struct *task, struct pt_regs *regs)
{
	return regs->r10;
}

static inline void
syscall_set_return_value(struct task_struct *task, struct pt_regs *regs,
			 int error, long val)
{
	regs->r10 = (long)error ?: val;
}

static inline void
syscall_get_arguments(struct task_struct *task, struct pt_regs *regs,
		      unsigned long *args)
{
	args[0] = regs->orig_r10;
	args[1] = regs->r11;
	args[2] = regs->r12;
	args[3] = regs->r13;
	args[4] = regs->mof;
	args[5] = regs->srp;
}

static inline void
syscall_set_arguments(struct task_struct *task, struct pt_regs *regs,
		      const unsigned long *args)
{
	regs->orig_r10 = args[0];
	regs->r11 = args[1];
	regs->r12 = args[2];
	regs->r13 = args[3];
	regs->mof = args[4];
	regs->srp = args[5];
}

static inline int syscall_get_arch(struct task_struct *task)
{
	return AUDIT_ARCH_CRIS;
}

#endif /* _ASM_CRIS_SYSCALL_H */
