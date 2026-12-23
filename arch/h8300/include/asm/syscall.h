/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __ASM_H8300_SYSCALLS_32_H
#define __ASM_H8300_SYSCALLS_32_H

#ifdef __KERNEL__

#include <linux/compiler.h>
#include <linux/err.h>
#include <linux/linkage.h>
#include <linux/types.h>
#include <linux/ptrace.h>
#include <uapi/linux/audit.h>

static inline int
syscall_get_nr(struct task_struct *task, struct pt_regs *regs)
{
	return regs->orig_er0;
}

static inline void
syscall_set_nr(struct task_struct *task, struct pt_regs *regs, int nr)
{
	regs->orig_er0 = nr;
}

static inline void
syscall_rollback(struct task_struct *task, struct pt_regs *regs)
{
	regs->er0 = regs->orig_er0;
}

static inline long
syscall_get_error(struct task_struct *task, struct pt_regs *regs)
{
	return IS_ERR_VALUE(regs->er0) ? regs->er0 : 0;
}

static inline long
syscall_get_return_value(struct task_struct *task, struct pt_regs *regs)
{
	return regs->er0;
}

static inline void
syscall_set_return_value(struct task_struct *task, struct pt_regs *regs,
			 int error, long val)
{
	regs->er0 = (long)error ?: val;
}

static inline void
syscall_get_arguments(struct task_struct *task, struct pt_regs *regs,
		      unsigned long *args)
{
	*args++ = regs->er1;
	*args++ = regs->er2;
	*args++ = regs->er3;
	*args++ = regs->er4;
	*args++ = regs->er5;
	*args   = regs->er6;
}

static inline void
syscall_set_arguments(struct task_struct *task, struct pt_regs *regs,
		      const unsigned long *args)
{
	regs->er1 = *args++;
	regs->er2 = *args++;
	regs->er3 = *args++;
	regs->er4 = *args++;
	regs->er5 = *args++;
	regs->er6 = *args;
}

static inline int
syscall_get_arch(struct task_struct *task)
{
	return AUDIT_ARCH_H8300;
}


/* Misc syscall related bits */
asmlinkage long do_syscall_trace_enter(struct pt_regs *regs);
asmlinkage void do_syscall_trace_leave(struct pt_regs *regs);

#endif /* __KERNEL__ */
#endif /* __ASM_H8300_SYSCALLS_32_H */
