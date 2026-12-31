/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __ASM_AVR32_IRQ_H
#define __ASM_AVR32_IRQ_H

/* the interrupt controllers are irq domains, 0 is not a valid number */
#define NR_IRQS		64

#include <asm-generic/irq.h>

#ifndef __ASSEMBLER__
struct pt_regs;

asmlinkage void do_IRQ(int level, struct pt_regs *regs);

/* lines of a group of the INTC that request an interrupt */
extern unsigned long intc_get_pending(unsigned int group);
#endif

#endif /* __ASM_AVR32_IRQ_H */
