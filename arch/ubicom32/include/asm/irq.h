/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_IRQ_H
#define _ASM_UBICOM32_IRQ_H

#include <asm/ubicom32.h>

/*
 * The interrupts of the PCIe ports follow the interrupts of the chip: one INTx
 * and 16 MSI for each of the two ports.
 */
#ifdef CONFIG_PCI
#define NR_IRQS		(INTERRUPT_COUNT + 2 + 2 * 16)
#else
#define NR_IRQS		INTERRUPT_COUNT
#endif

#include <asm-generic/irq.h>

extern int irq_soft_alloc(unsigned int *soft);
extern void init_soft_interrupts(void);
extern void ack_bad_irq(unsigned int irq);
extern void do_IRQ(struct pt_regs *regs, unsigned int irq);

#endif /* _ASM_UBICOM32_IRQ_H */
