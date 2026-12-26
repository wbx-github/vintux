/*
 * Magic syscall break down functions
 *
 * Copyright 2010 Analog Devices Inc.
 *
 * Licensed under the GPL-2 or later.
 */

#ifndef __ASM_BLACKFIN_SYSCALL_H__
#define __ASM_BLACKFIN_SYSCALL_H__

/*
 * Blackfin syscalls are simple:
 *	enter:
 *		p0: syscall number
 *		r{0,1,2,3,4,5}: syscall args 0,1,2,3,4,5
 *	exit:
 *		r0: return/error value
 */

#include <uapi/linux/audit.h>
#include <linux/err.h>
#include <linux/sched.h>
#include <asm/ptrace.h>

#define AUDIT_ARCH_BLACKFIN	(EM_BLACKFIN|__AUDIT_ARCH_LE)

static inline long
syscall_get_nr(struct task_struct *task, struct pt_regs *regs)
{
	return regs->p0;
}

static inline void
syscall_rollback(struct task_struct *task, struct pt_regs *regs)
{
	regs->p0 = regs->orig_p0;
}

static inline long
syscall_get_error(struct task_struct *task, struct pt_regs *regs)
{
	return IS_ERR_VALUE(regs->r0) ? regs->r0 : 0;
}

static inline long
syscall_get_return_value(struct task_struct *task, struct pt_regs *regs)
{
	return regs->r0;
}

static inline void
syscall_set_return_value(struct task_struct *task, struct pt_regs *regs,
                         int error, long val)
{
	regs->r0 = error ? -error : val;
}

static inline void
syscall_set_nr(struct task_struct *task, struct pt_regs *regs, int nr)
{
	regs->p0 = nr;
}

static inline void
syscall_get_arguments(struct task_struct *task, struct pt_regs *regs,
		      unsigned long *args)
{
	/* the first argument may be overwritten by the return value */
	args[0] = regs->orig_r0;
	args[1] = regs->r1;
	args[2] = regs->r2;
	args[3] = regs->r3;
	args[4] = regs->r4;
	args[5] = regs->r5;
}

static inline void
syscall_set_arguments(struct task_struct *task, struct pt_regs *regs,
		      const unsigned long *args)
{
	regs->r0 = args[0];
	regs->orig_r0 = args[0];
	regs->r1 = args[1];
	regs->r2 = args[2];
	regs->r3 = args[3];
	regs->r4 = args[4];
	regs->r5 = args[5];
}

static inline int syscall_get_arch(struct task_struct *task)
{
	return AUDIT_ARCH_BLACKFIN;
}

#endif
