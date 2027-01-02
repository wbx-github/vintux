// SPDX-License-Identifier: GPL-2.0
/*
 * High-level interrupt handling
 */

#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/irq.h>

#include <asm/irq_regs.h>
#include <asm/machdep.h>
#include <asm/traps.h>

void __init init_IRQ(void)
{
	mach_init_irqs();
}

asmlinkage void do_IRQ(unsigned int irq, struct pt_regs *regs)
{
	struct pt_regs *old_regs = set_irq_regs(regs);

	irq_enter();
	generic_handle_irq(irq);
	irq_exit();
	set_irq_regs(old_regs);
}
