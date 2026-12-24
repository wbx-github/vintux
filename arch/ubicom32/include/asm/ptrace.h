/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_PTRACE_H
#define _ASM_UBICOM32_PTRACE_H

#include <uapi/asm/ptrace.h>

/*
 * The numbers are not in the user header, they would clash with the enum of
 * <sys/ptrace.h>.
 */
#define PTRACE_GETREGS		12
#define PTRACE_SETREGS		13

#ifndef __ASSEMBLY__

extern int __user_mode(unsigned long sp);

#define user_mode(regs)			__user_mode((regs)->an[7])
#define instruction_pointer(regs)	((regs)->pc)
#define user_stack_pointer(regs)	((regs)->an[7])
#define kernel_stack_pointer(regs)	((regs)->an[7])
#define profile_pc(regs)		instruction_pointer(regs)
#define regs_return_value(regs)		((regs)->dn[0])
/* a stack frame holds the regs and 8 bytes of padding */
#define current_pt_regs()		task_pt_regs(current)

static inline void instruction_pointer_set(struct pt_regs *regs,
					   unsigned long val)
{
	regs->pc = val;
}

#endif /* __ASSEMBLY__ */

#endif /* _ASM_UBICOM32_PTRACE_H */
