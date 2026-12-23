/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _CRIS_PTRACE_H
#define _CRIS_PTRACE_H

#include <uapi/asm/ptrace.h>


/* Arbitrarily choose the same ptrace numbers as used by the Sparc code. */
#define PTRACE_GETREGS            12
#define PTRACE_SETREGS            13

#include <arch/system.h>

#define profile_pc(regs) instruction_pointer(regs)
#define current_user_stack_pointer() rdusp()
/* the user stack pointer is not part of the frame */
#define user_stack_pointer(regs) rdusp()
#define kernel_stack_pointer(regs) ((unsigned long)((regs) + 1))

static inline long regs_return_value(struct pt_regs *regs)
{
	return regs->r10;
}

extern void do_syscall_trace(void);

#endif /* _CRIS_PTRACE_H */
