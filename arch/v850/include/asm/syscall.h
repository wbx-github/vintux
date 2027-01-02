/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_SYSCALL_H
#define _ASM_V850_SYSCALL_H

#include <linux/err.h>
#include <linux/sched.h>
#include <linux/string.h>
#include <linux/types.h>
#include <uapi/linux/audit.h>
#include <asm/ptrace.h>

extern void * const sys_call_table[];

static inline int syscall_get_nr(struct task_struct *task,
				 struct pt_regs *regs)
{
	return PT_REGS_SYSCALL(regs);
}

static inline void syscall_set_nr(struct task_struct *task,
				  struct pt_regs *regs, int nr)
{
	PT_REGS_SET_SYSCALL(regs, nr);
}

static inline void syscall_rollback(struct task_struct *task,
				    struct pt_regs *regs)
{
	/* r10 is only used for the return value */
}

static inline long syscall_get_error(struct task_struct *task,
				     struct pt_regs *regs)
{
	return IS_ERR_VALUE(regs->gpr[GPR_RVAL]) ? regs->gpr[GPR_RVAL] : 0;
}

static inline long syscall_get_return_value(struct task_struct *task,
					    struct pt_regs *regs)
{
	return regs->gpr[GPR_RVAL];
}

static inline void syscall_set_return_value(struct task_struct *task,
					    struct pt_regs *regs,
					    int error, long val)
{
	regs->gpr[GPR_RVAL] = (long)error ?: val;
}

/* r6 - r9, r13 and r14 */
static inline void syscall_get_arguments(struct task_struct *task,
					 struct pt_regs *regs,
					 unsigned long *args)
{
	memcpy(args, &regs->gpr[GPR_ARG0], 4 * sizeof(args[0]));
	memcpy(args + 4, &regs->gpr[13], 2 * sizeof(args[0]));
}

static inline void syscall_set_arguments(struct task_struct *task,
					 struct pt_regs *regs,
					 const unsigned long *args)
{
	memcpy(&regs->gpr[GPR_ARG0], args, 4 * sizeof(args[0]));
	memcpy(&regs->gpr[13], args + 4, 2 * sizeof(args[0]));
}

static inline int syscall_get_arch(struct task_struct *task)
{
	return AUDIT_ARCH_V850;
}

#endif /* _ASM_V850_SYSCALL_H */
