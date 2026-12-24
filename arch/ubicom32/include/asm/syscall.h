/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_SYSCALL_H
#define _ASM_UBICOM32_SYSCALL_H

#include <uapi/linux/audit.h>
#include <linux/err.h>
#include <linux/sched.h>
#include <asm/ptrace.h>

extern void * const sys_call_table[];

static inline int syscall_get_nr(struct task_struct *task, struct pt_regs *regs)
{
	return regs->dn[8];
}

static inline void syscall_set_nr(struct task_struct *task,
				  struct pt_regs *regs, int nr)
{
	regs->dn[8] = nr;
}

static inline void syscall_rollback(struct task_struct *task,
				    struct pt_regs *regs)
{
	regs->dn[0] = regs->original_dn_0;
}

static inline long syscall_get_error(struct task_struct *task,
				     struct pt_regs *regs)
{
	return IS_ERR_VALUE(regs->dn[0]) ? regs->dn[0] : 0;
}

static inline long syscall_get_return_value(struct task_struct *task,
					    struct pt_regs *regs)
{
	return regs->dn[0];
}

static inline void syscall_set_return_value(struct task_struct *task,
					    struct pt_regs *regs,
					    int error, long val)
{
	regs->dn[0] = (long)error ?: val;
}

static inline void syscall_get_arguments(struct task_struct *task,
					 struct pt_regs *regs,
					 unsigned long *args)
{
	args[0] = regs->original_dn_0;
	memcpy(&args[1], &regs->dn[1], 5 * sizeof(args[0]));
}

static inline void syscall_set_arguments(struct task_struct *task,
					 struct pt_regs *regs,
					 const unsigned long *args)
{
	regs->dn[0] = args[0];
	regs->original_dn_0 = args[0];
	memcpy(&regs->dn[1], &args[1], 5 * sizeof(args[0]));
}

static inline int syscall_get_arch(struct task_struct *task)
{
	return EM_UBICOM32;
}

#endif /* _ASM_UBICOM32_SYSCALL_H */
