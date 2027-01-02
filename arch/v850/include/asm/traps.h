/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_TRAPS_H
#define _ASM_V850_TRAPS_H

#include <linux/linkage.h>

struct pt_regs;

/* called from entry.S */
asmlinkage void do_IRQ(unsigned int irq, struct pt_regs *regs);
asmlinkage void do_trap(unsigned int nr, struct pt_regs *regs);
asmlinkage void do_dbtrap(struct pt_regs *regs);
asmlinkage void do_nmi(unsigned int nr, struct pt_regs *regs);
asmlinkage void do_work_pending(struct pt_regs *regs);
asmlinkage long do_syscall_trace_enter(struct pt_regs *regs);
asmlinkage void do_syscall_trace_leave(struct pt_regs *regs);

#endif /* _ASM_V850_TRAPS_H */
