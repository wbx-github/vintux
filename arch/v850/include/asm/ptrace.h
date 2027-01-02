/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_PTRACE_H
#define _ASM_V850_PTRACE_H

#include <uapi/asm/ptrace.h>

/* system registers */
#define SR_EIPC		0
#define SR_EIPSW	1
#define SR_FEPC		2
#define SR_FEPSW	3
#define SR_ECR		4
#define SR_PSW		5
#define SR_CTPC		16
#define SR_CTPSW	17
#define SR_DBPC		18
#define SR_DBPSW	19
#define SR_CTBP		20

/* program status word */
#define PSW_NP		0x80	/* handling an NMI */
#define PSW_EP		0x40	/* handling an exception */
#define PSW_ID		0x20	/* interrupts disabled */
#define PSW_FLAGS	0x1f	/* the flags that user space can change */

#ifndef __ASSEMBLER__

struct task_struct;

#define user_mode(regs)			(!(regs)->kernel_mode)
#define instruction_pointer(regs)	((regs)->pc)
#define profile_pc(regs)		instruction_pointer(regs)
#define user_stack_pointer(regs)	((regs)->gpr[GPR_SP])
#define kernel_stack_pointer(regs)	((regs)->gpr[GPR_SP])

/* The system call number is stored in the place of r0. */
#define PT_REGS_SYSCALL(regs)		((long)(regs)->gpr[0])
#define PT_REGS_SET_SYSCALL(regs, nr)	((regs)->gpr[0] = (nr))

static inline unsigned long regs_return_value(struct pt_regs *regs)
{
	return regs->gpr[GPR_RVAL];
}

static inline void instruction_pointer_set(struct pt_regs *regs,
					   unsigned long val)
{
	regs->pc = val;
}

#define task_pt_regs(task) \
	((struct pt_regs *)(task_stack_page(task) + THREAD_SIZE) - 1)
#define current_pt_regs()	task_pt_regs(current)

#endif /* !__ASSEMBLER__ */

#endif /* _ASM_V850_PTRACE_H */
