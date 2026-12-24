/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_LM32_PTRACE_H
#define _ASM_LM32_PTRACE_H

#include <uapi/asm/ptrace.h>

/* value of pt_regs.syscallno outside of system calls */
#define NO_SYSCALL		(-1)

#ifndef __ASSEMBLER__

#include <linux/types.h>

struct pt_regs {
	union {
		struct user_pt_regs user_regs;
		struct {
			unsigned long r0, r1, r2, r3, r4, r5, r6, r7;
			unsigned long r8, r9, r10, r11, r12, r13, r14, r15;
			unsigned long r16, r17, r18, r19, r20, r21, r22, r23;
			unsigned long r24, r25, gp, fp, sp, ra, ea, ba;
			unsigned int pt_mode;
		};
	};
	/* not visible to user space */
	unsigned long ie;	/* IE register at the entry */
	unsigned long orig_r1;	/* first argument of the system call */
	long syscallno;		/* number of the system call or NO_SYSCALL */
};

/* bits of the IE register */
#define LM32_IE_IE		0x1	/* interrupts enabled */
#define LM32_IE_EIE		0x2	/* IE before an exception, set by eret */
#define LM32_IE_BIE		0x4	/* IE before a debug exception */

#define user_mode(regs)		((regs)->pt_mode == PT_MODE_USER)

#define instruction_pointer(regs)	((regs)->ea)
#define user_stack_pointer(regs)	((regs)->sp)
#define kernel_stack_pointer(regs)	((regs)->sp)
#define profile_pc(regs)		instruction_pointer(regs)

static inline void instruction_pointer_set(struct pt_regs *regs,
					   unsigned long val)
{
	regs->ea = val;
}

static inline unsigned long regs_return_value(struct pt_regs *regs)
{
	return regs->r1;
}

static __always_inline bool regs_irqs_disabled(struct pt_regs *regs)
{
	return !user_mode(regs) && !(regs->ie & LM32_IE_EIE);
}

#define current_pt_regs()	task_pt_regs(current)

#endif /* !__ASSEMBLER__ */

#endif /* _ASM_LM32_PTRACE_H */
