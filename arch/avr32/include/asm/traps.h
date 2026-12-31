/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2004-2006 Atmel Corporation
 */
#ifndef __ASM_AVR32_TRAPS_H
#define __ASM_AVR32_TRAPS_H

#include <linux/linkage.h>
#include <linux/list.h>
#include <linux/types.h>

struct pt_regs;

struct undef_hook {
	struct list_head node;
	u32 insn_mask;
	u32 insn_val;
	int (*fn)(struct pt_regs *regs, u32 insn);
};

void register_undef_hook(struct undef_hook *hook);
void unregister_undef_hook(struct undef_hook *hook);

/* called by the low-level exception handlers */
asmlinkage void do_nmi(unsigned long ecr, struct pt_regs *regs);
asmlinkage void do_critical_exception(unsigned long ecr, struct pt_regs *regs);
asmlinkage void do_address_exception(unsigned long ecr, struct pt_regs *regs);
asmlinkage void do_illegal_opcode(unsigned long ecr, struct pt_regs *regs);
asmlinkage void do_fpe(unsigned long ecr, struct pt_regs *regs);
asmlinkage void do_page_fault(unsigned long ecr, struct pt_regs *regs);
asmlinkage void do_bus_error(unsigned long addr, int write_access,
			     struct pt_regs *regs);

#endif /* __ASM_AVR32_TRAPS_H */
