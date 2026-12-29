/* SPDX-License-Identifier: GPL-2.0-or-later */
/* syscall parameter access functions
 *
 * Copyright (C) 2009 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */

#ifndef _ASM_SYSCALL_H
#define _ASM_SYSCALL_H

#include <linux/err.h>
#include <uapi/linux/audit.h>
#include <asm/ptrace.h>

/*
 * Get the system call number or -1
 */
static inline long syscall_get_nr(struct task_struct *task,
				  struct pt_regs *regs)
{
	return regs->syscallno;
}

/*
 * Set the system call number
 * - a tracer does this on syscall entry, syscall_trace_entry() returns it
 */
static inline void syscall_set_nr(struct task_struct *task,
				  struct pt_regs *regs, int nr)
{
	regs->syscallno = nr;
}

/*
 * Restore the clobbered GR8 register
 * (1st syscall arg was overwritten with syscall return or error)
 */
static inline void syscall_rollback(struct task_struct *task,
				    struct pt_regs *regs)
{
	regs->gr8 = regs->orig_gr8;
}

/*
 * See if the syscall return value is an error, returning it if it is and 0 if
 * not
 */
static inline long syscall_get_error(struct task_struct *task,
				     struct pt_regs *regs)
{
	return IS_ERR_VALUE(regs->gr8) ? regs->gr8 : 0;
}

/*
 * Get the syscall return value
 */
static inline long syscall_get_return_value(struct task_struct *task,
					    struct pt_regs *regs)
{
	return regs->gr8;
}

/*
 * Set the syscall return value
 */
static inline void syscall_set_return_value(struct task_struct *task,
					    struct pt_regs *regs,
					    int error, long val)
{
	regs->gr8 = (long) error ?: val;
}

/*
 * Retrieve the system call arguments
 */
static inline void syscall_get_arguments(struct task_struct *task,
					 struct pt_regs *regs,
					 unsigned long *args)
{
	/* Argument pattern is: GR8, GR9, GR10, GR11, GR12, GR13 */
	args[0] = regs->orig_gr8;
	args[1] = regs->gr9;
	args[2] = regs->gr10;
	args[3] = regs->gr11;
	args[4] = regs->gr12;
	args[5] = regs->gr13;
}

/*
 * Alter the system call arguments
 */
static inline void syscall_set_arguments(struct task_struct *task,
					 struct pt_regs *regs,
					 const unsigned long *args)
{
	regs->orig_gr8	= args[0];
	regs->gr8	= args[0];
	regs->gr9	= args[1];
	regs->gr10	= args[2];
	regs->gr11	= args[3];
	regs->gr12	= args[4];
	regs->gr13	= args[5];
}

static inline int syscall_get_arch(struct task_struct *task)
{
	return AUDIT_ARCH_FRV;
}

#endif /* _ASM_SYSCALL_H */
