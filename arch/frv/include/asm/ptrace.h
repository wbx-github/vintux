/* SPDX-License-Identifier: GPL-2.0-or-later */
/* ptrace.h: ptrace() relevant definitions
 *
 * Copyright (C) 2003 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */
#ifndef _ASM_PTRACE_H
#define _ASM_PTRACE_H

#include <asm/irq_regs.h>
#include <asm/spr-regs.h>
#include <uapi/asm/ptrace.h>

#define in_syscall(regs) (((regs)->tbr & TBR_TT) == TBR_TT_TRAP0)
#ifndef __ASSEMBLER__

struct task_struct;

/*
 * we dedicate GR28 to keeping a pointer to the current exception frame
 * - gr28 is destroyed on entry to the kernel from userspace
 */
register struct pt_regs *__frame asm("gr28");

#define user_mode(regs)			(!((regs)->psr & PSR_S))
#define instruction_pointer(regs)	((regs)->pc)
#define user_stack_pointer(regs)	((regs)->sp)
#define current_pt_regs()		(__frame)

extern unsigned long user_stack(const struct pt_regs *);
#define profile_pc(regs) ((regs)->pc)

#define task_pt_regs(task) ((task)->thread.frame0)

#define arch_has_single_step()	(1)

static inline unsigned long regs_return_value(struct pt_regs *regs)
{
	return regs->gr8;
}

#endif /* !__ASSEMBLER__ */
#endif /* _ASM_PTRACE_H */
