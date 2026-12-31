/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2004-2006 Atmel Corporation
 */
#ifndef __ASM_AVR32_PTRACE_H
#define __ASM_AVR32_PTRACE_H

#include <uapi/asm/ptrace.h>

#ifndef __ASSEMBLER__

#include <asm/ocd.h>

#define arch_has_single_step()		(1)

#define arch_ptrace_attach(child)       ocd_enable(child)

#define user_mode(regs)                 (((regs)->sr & MODE_MASK) == MODE_USER)
#define instruction_pointer(regs)       ((regs)->pc)
#define profile_pc(regs)                instruction_pointer(regs)
#define user_stack_pointer(regs)	((regs)->sp)

static inline unsigned long regs_return_value(struct pt_regs *regs)
{
	return regs->r12;
}

static inline bool regs_irqs_disabled(struct pt_regs *regs)
{
	return regs->sr & SR_GM;
}

static inline int valid_user_regs(struct pt_regs *regs)
{
	/*
	 * Some of the Java bits might be acceptable if/when we
	 * implement some support for that stuff...
	 */
	if ((regs->sr & 0xffff0000) == 0)
		return 1;

	/*
	 * Force status register flags to be sane and report this
	 * illegal behaviour...
	 */
	regs->sr &= 0x0000ffff;
	return 0;
}


#endif /* ! __ASSEMBLER__ */
#endif /* __ASM_AVR32_PTRACE_H */
