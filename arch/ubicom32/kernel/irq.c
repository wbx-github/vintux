// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/kernel/irq.c
 *   Ubicom32 architecture IRQ support.
 *
 * (C) Copyright 2009, Ubicom, Inc.
 * (C) Copyright 2007, Greg Ungerer <gerg@snapgear.com>
 *
 * This file is part of the Ubicom32 Linux Kernel Port.
 *
 * The Ubicom32 Linux Kernel Port is free software: you can redistribute
 * it and/or modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, either version 2 of the
 * License, or (at your option) any later version.
 *
 * The Ubicom32 Linux Kernel Port is distributed in the hope that it
 * will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See
 * the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with the Ubicom32 Linux Kernel Port.  If not,
 * see <http://www.gnu.org/licenses/>.
 *
 * Ubicom32 implementation derived from (with many thanks):
 *   arch/m68knommu
 *   arch/blackfin
 *   arch/parisc
 */

#include <linux/cpu.h>
#include <linux/hardirq.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/kernel.h>
#include <linux/kernel_stat.h>
#include <linux/proc_fs.h>
#include <linux/ratelimit.h>
#include <linux/seq_file.h>

#include <asm/devtree.h>
#include <asm/irq_regs.h>
#include <asm/pic.h>
#include <asm/processor.h>

extern char __ubicom32_idle_start[], __ubicom32_idle_end[];

/* bit mask of the software interrupts that are free for Linux */
static unsigned int irq_soft_avail;

static void ubicom32_irq_enable(struct irq_data *d)
{
	ubicom32_clear_interrupt(d->irq);
	pic_enable_vector(d->irq);
}

static void ubicom32_irq_disable(struct irq_data *d)
{
	pic_disable_vector(d->irq);
}

static void ubicom32_irq_mask_ack(struct irq_data *d)
{
	pic_mask_vector(d->irq);
	ubicom32_clear_interrupt(d->irq);
}

static void ubicom32_irq_mask(struct irq_data *d)
{
	pic_mask_vector(d->irq);
}

static void ubicom32_irq_unmask(struct irq_data *d)
{
	pic_unmask_vector(d->irq);
}

static struct irq_chip ubicom32_irq_chip = {
	.name		= "Ubicom32",
	.irq_enable	= ubicom32_irq_enable,
	.irq_disable	= ubicom32_irq_disable,
	.irq_mask_ack	= ubicom32_irq_mask_ack,
	.irq_mask	= ubicom32_irq_mask,
	.irq_unmask	= ubicom32_irq_unmask,
};

/*
 * do_IRQ()
 *	Primary interface for handling IRQs, the PIC thread lets the Linux thread
 *	continue here.  Interrupts are disabled.
 */
asmlinkage void do_IRQ(struct pt_regs *regs, unsigned int irq)
{
	struct thread_info *ti = current_thread_info();
	struct pt_regs *oldregs = set_irq_regs(regs);

	ti->interrupt_nesting++;
	ti->irq = irq;

	irq_enter();
	generic_handle_irq(irq);
	irq_exit();

	ti->interrupt_nesting--;
	set_irq_regs(oldregs);

	/* The idle loop may not suspend now, there can be work to do. */
	if (regs->pc >= (unsigned long)__ubicom32_idle_start &&
	    regs->pc < (unsigned long)__ubicom32_idle_end)
		regs->pc = (unsigned long)__ubicom32_idle_end;
}

/*
 * irq_soft_alloc()
 *	Allocate a software interrupt.
 */
int irq_soft_alloc(unsigned int *soft)
{
	if (irq_soft_avail == 0) {
		pr_notice("no soft irqs to allocate\n");
		return -EFAULT;
	}

	*soft = ffs(irq_soft_avail) - 1;
	irq_soft_avail &= ~(1 << (*soft));
	return 0;
}

void ack_bad_irq(unsigned int irq)
{
	pr_err_ratelimited("IRQ: unexpected irq=%d\n", irq);
	pic_mask_vector(irq);
	ubicom32_clear_interrupt(irq);
}

/*
 * init_soft_interrupts()
 *	Ask the processor node which software interrupts are free.
 */
void __init init_soft_interrupts(void)
{
	irq_soft_avail = 0;
	if (processor_interrupts(&irq_soft_avail, NULL) < 0)
		pr_warn("No Soft IRQ(s) available\n");
	irq_soft_avail &= ((1 << 24) - 1);
}

void __init init_IRQ(void)
{
	struct devtree_node *iter = NULL;
	struct devtree_node *p;
	unsigned int mask = 0;
	unsigned int reserved;
	int irq;

	for (irq = 0; irq < INTERRUPT_COUNT; irq++)
		irq_set_chip_and_handler(irq, &ubicom32_irq_chip,
					 handle_level_irq);

	/*
	 * The send interrupts of the device tree nodes and the software
	 * interrupts that were not given to Linux belong to the other threads.
	 * Only change the handler, the vectors must not be touched here.
	 */
	p = devtree_find_next(&iter);
	while (p) {
		unsigned char sendirq, recvirq;

		devtree_irq(p, &sendirq, &recvirq);
		if (sendirq < INTERRUPT_COUNT) {
			irq_set_handler_locked(irq_get_irq_data(sendirq),
					       handle_bad_irq);
			if (sendirq < 32)
				mask |= 1 << sendirq;
		}
		if (recvirq < 24)
			mask |= 1 << recvirq;
		p = devtree_find_next(&iter);
	}

	reserved = ~irq_soft_avail & ~mask;
	for (irq = 0; irq < 24; irq++) {
		if (reserved & (1 << irq))
			irq_set_handler_locked(irq_get_irq_data(irq),
					       handle_bad_irq);
	}

	/* Start the PIC thread, it delivers all interrupts to Linux. */
	pic_init();
}
