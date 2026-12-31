// SPDX-License-Identifier: GPL-2.0-only
/*
 * Interrupt controller of the AT32AP CPUs
 *
 * Copyright (C) 2006, 2008 Atmel Corporation
 */
#include <linux/hardirq.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/irq.h>
#include <linux/irqchip.h>
#include <linux/irqdomain.h>
#include <linux/linkage.h>
#include <linux/of_address.h>
#include <linux/seq_file.h>

#include <asm/irq.h>
#include <asm/irq_regs.h>
#include <asm/sysreg.h>

/* there are 32 lines per group, but only one priority and vector */
#define INTC_NR_GROUPS		64

#define INTC_INTPR(group)	(0x0000 + 4 * (group))
#define INTC_INTREQ(group)	(0x0100 + 4 * (group))
#define INTC_INTCAUSE(level)	(0x020c - 4 * (level))

static void __iomem *intc_regs __ro_after_init;
static struct irq_domain *intc_domain __ro_after_init;

/*
 * TODO: We may be able to implement mask/unmask by setting IxM flags
 * in the status register.
 */
static void intc_mask_irq(struct irq_data *d)
{
}

static void intc_unmask_irq(struct irq_data *d)
{
}

static struct irq_chip intc_chip = {
	.name		= "intc",
	.irq_mask	= intc_mask_irq,
	.irq_unmask	= intc_unmask_irq,
};

/*
 * By the time we get here, we have saved all registers, and all interrupts of
 * this level and below are masked.
 */
asmlinkage void do_IRQ(int level, struct pt_regs *regs)
{
	struct pt_regs *old_regs;
	unsigned int group;
	unsigned long status_reg;

	local_irq_disable();

	old_regs = set_irq_regs(regs);

	irq_enter();

	group = __raw_readl(intc_regs + INTC_INTCAUSE(level)) &
		(INTC_NR_GROUPS - 1);
	generic_handle_domain_irq(intc_domain, group);

	/*
	 * Clear all interrupt level masks so that we may handle
	 * interrupts during softirq processing.  If this is a nested
	 * interrupt, interrupts must stay globally disabled until we
	 * return.
	 */
	status_reg = sysreg_read(SR);
	status_reg &= ~(SYSREG_BIT(I0M) | SYSREG_BIT(I1M)
			| SYSREG_BIT(I2M) | SYSREG_BIT(I3M));
	sysreg_write(SR, status_reg);

	irq_exit();

	set_irq_regs(old_regs);
}

unsigned long intc_get_pending(unsigned int group)
{
	return __raw_readl(intc_regs + INTC_INTREQ(group));
}
EXPORT_SYMBOL_GPL(intc_get_pending);

static int intc_map(struct irq_domain *d, unsigned int irq, irq_hw_number_t hw)
{
	irq_set_chip_and_handler(irq, &intc_chip, handle_simple_irq);
	return 0;
}

static const struct irq_domain_ops intc_domain_ops = {
	.map	= intc_map,
	.xlate	= irq_domain_xlate_onecell,
};

static int __init intc_init(struct device_node *np, struct device_node *parent)
{
	extern void _evba(void);
	extern void irq_level0(void);
	unsigned int i;
	u32 offset;

	intc_regs = of_iomap(np, 0);
	if (!intc_regs)
		panic("%pOF: failed to map registers\n", np);

	/* Initialize all interrupts to level 0 (lowest priority). */
	offset = (unsigned long)&irq_level0 - (unsigned long)&_evba;
	for (i = 0; i < INTC_NR_GROUPS; i++)
		__raw_writel(offset, intc_regs + INTC_INTPR(i));

	intc_domain = irq_domain_create_linear(of_fwnode_handle(np),
					       INTC_NR_GROUPS,
					       &intc_domain_ops, NULL);
	if (!intc_domain)
		panic("%pOF: failed to create the irq domain\n", np);

	/* Unmask all interrupt levels */
	sysreg_write(SR, (sysreg_read(SR)
			  & ~(SR_I3M | SR_I2M | SR_I1M | SR_I0M)));

	return 0;
}
IRQCHIP_DECLARE(at32ap_intc, "atmel,at32ap-intc", intc_init);

void __init init_IRQ(void)
{
	irqchip_init();
	if (!intc_domain)
		panic("There is no atmel,at32ap-intc in the device tree\n");
}
