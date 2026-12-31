/* SPDX-License-Identifier: GPL-2.0 */
/* See asm-generic/syscall.h for descriptions of what we must do here. */
#ifndef __ASM_AVR32_SYSCALL_H
#define __ASM_AVR32_SYSCALL_H

#include <uapi/linux/audit.h>
#include <linux/elf-em.h>
#include <linux/err.h>
#include <linux/sched.h>
#include <asm/ptrace.h>

/*
 * r8 has the number, r12, r11, r10, r9, r5 and r3 the arguments and r12 the
 * result.
 */
extern const void * const sys_call_table[];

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
	regs->r12 = regs->r12_orig;
}

static inline long syscall_get_error(struct task_struct *task,
				     struct pt_regs *regs)
{
	return IS_ERR_VALUE(regs->r12) ? regs->r12 : 0;
}

static inline long syscall_get_return_value(struct task_struct *task,
					    struct pt_regs *regs)
{
	return regs->r12;
}

static inline void syscall_set_return_value(struct task_struct *task,
					    struct pt_regs *regs,
					    int error, long val)
{
	regs->r12 = (long)error ?: val;
}

static inline void syscall_get_arguments(struct task_struct *task,
					 struct pt_regs *regs,
					 unsigned long *args)
{
	args[0] = regs->r12_orig;
	args[1] = regs->r11;
	args[2] = regs->r10;
	args[3] = regs->r9;
	args[4] = regs->r5;
	args[5] = regs->r3;
}

static inline void syscall_set_arguments(struct task_struct *task,
					 struct pt_regs *regs,
					 const unsigned long *args)
{
	regs->r12_orig = args[0];
	regs->r12 = args[0];
	regs->r11 = args[1];
	regs->r10 = args[2];
	regs->r9 = args[3];
	regs->r5 = args[4];
	regs->r3 = args[5];
}

static inline int syscall_get_arch(struct task_struct *task)
{
	return AUDIT_ARCH_AVR32;
}

#endif /* __ASM_AVR32_SYSCALL_H */
