/*
 * Access to user system call parameters and results
 *
 * Copyright (C) 2008 Imagination Technologies Ltd.
 *
 * This copyrighted material is made available to anyone wishing to use,
 * modify, copy, or redistribute it subject to the terms and conditions
 * of the GNU General Public License v.2.
 *
 * See asm-generic/syscall.h for descriptions of what we must do here.
 */

#ifndef _ASM_METAG_SYSCALL_H
#define _ASM_METAG_SYSCALL_H

#include <linux/sched.h>
#include <uapi/linux/audit.h>
#include <linux/err.h>

static inline long syscall_get_nr(struct task_struct *task,
				  struct pt_regs *regs)
{
	return task->thread.in_syscall ? regs->ctx.DX[0].U1 : -1;
}

static inline void syscall_rollback(struct task_struct *task,
				    struct pt_regs *regs)
{
	/* do nothing */
}

static inline long syscall_get_error(struct task_struct *task,
				     struct pt_regs *regs)
{
	unsigned long error = regs->ctx.DX[0].U0;
	return IS_ERR_VALUE(error) ? error : 0;
}

static inline long syscall_get_return_value(struct task_struct *task,
					    struct pt_regs *regs)
{
	return regs->ctx.DX[0].U0;
}

static inline void syscall_set_return_value(struct task_struct *task,
					    struct pt_regs *regs,
					    int error, long val)
{
	regs->ctx.DX[0].U0 = (long) error ?: val;
}

static inline void syscall_set_nr(struct task_struct *task,
				  struct pt_regs *regs, int nr)
{
	regs->ctx.DX[0].U1 = nr;
}

static inline void syscall_get_arguments(struct task_struct *task,
					 struct pt_regs *regs,
					 unsigned long *args)
{
	args[0] = regs->ctx.DX[3].U1;
	args[1] = regs->ctx.DX[3].U0;
	args[2] = regs->ctx.DX[2].U1;
	args[3] = regs->ctx.DX[2].U0;
	args[4] = regs->ctx.DX[1].U1;
	args[5] = regs->ctx.DX[1].U0;
}

static inline void syscall_set_arguments(struct task_struct *task,
					 struct pt_regs *regs,
					 const unsigned long *args)
{
	regs->ctx.DX[3].U1 = args[0];
	regs->ctx.DX[3].U0 = args[1];
	regs->ctx.DX[2].U1 = args[2];
	regs->ctx.DX[2].U0 = args[3];
	regs->ctx.DX[1].U1 = args[4];
	regs->ctx.DX[1].U0 = args[5];
}

static inline int syscall_get_arch(struct task_struct *task)
{
	return AUDIT_ARCH_METAG;
}

/* generic syscall table */
extern const void *sys_call_table[];

#endif	/* _ASM_METAG_SYSCALL_H */
