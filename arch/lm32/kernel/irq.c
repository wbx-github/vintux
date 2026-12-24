// SPDX-License-Identifier: GPL-2.0
/*
 * The interrupt controller of the LatticeMico32 CPU.
 *
 * Every input sets a bit in IP that stays set until it is written with one.
 * For a level interrupt this has to be done after the device has released the
 * line, as the bit is set again at once before; for an edge interrupt it has
 * to be done before the handler runs, so that no new edge is lost.
 *
 * The device tree gives the type in the second interrupt cell.  With a single
 * cell the interrupts are level triggered.
 */

#include <linux/entry-common.h>
#include <linux/init.h>
#include <linux/irq.h>
#include <linux/irqchip.h>
#include <linux/irqdomain.h>
#include <linux/linkage.h>
#include <linux/of.h>
#include <linux/seq_file.h>

#include <asm/irq_regs.h>

#define LM32_NR_HWIRQS	32

asmlinkage void do_irq(struct pt_regs *regs);

static struct irq_domain *lm32_pic_domain __ro_after_init;
static unsigned long irq_err_count;

static inline u32 lm32_pic_im(void)
{
	u32 im;

	asm volatile("rcsr	%0, IM" : "=r" (im));
	return im;
}

static inline void lm32_pic_set_im(u32 im)
{
	asm volatile("wcsr	IM, %0" : : "r" (im));
}

static inline u32 lm32_pic_ip(void)
{
	u32 ip;

	asm volatile("rcsr	%0, IP" : "=r" (ip));
	return ip;
}

static inline void lm32_pic_clear_ip(u32 ip)
{
	asm volatile("wcsr	IP, %0" : : "r" (ip));
}

static void lm32_pic_irq_mask(struct irq_data *d)
{
	lm32_pic_set_im(lm32_pic_im() & ~BIT(irqd_to_hwirq(d)));
}

static void lm32_pic_irq_unmask(struct irq_data *d)
{
	if (irqd_is_level_type(d))
		lm32_pic_clear_ip(BIT(irqd_to_hwirq(d)));
	lm32_pic_set_im(lm32_pic_im() | BIT(irqd_to_hwirq(d)));
}

static void lm32_pic_irq_ack(struct irq_data *d)
{
	lm32_pic_clear_ip(BIT(irqd_to_hwirq(d)));
}

static int lm32_pic_irq_set_type(struct irq_data *d, unsigned int type)
{
	switch (type) {
	case IRQ_TYPE_LEVEL_HIGH:
		irq_set_handler_locked(d, handle_level_irq);
		return 0;
	case IRQ_TYPE_EDGE_RISING:
		irq_set_handler_locked(d, handle_edge_irq);
		return 0;
	}
	return -EINVAL;
}

static struct irq_chip lm32_pic_chip = {
	.name		= "LM32 PIC",
	.irq_ack	= lm32_pic_irq_ack,
	.irq_mask	= lm32_pic_irq_mask,
	.irq_unmask	= lm32_pic_irq_unmask,
	.irq_set_type	= lm32_pic_irq_set_type,
};

static int lm32_pic_map(struct irq_domain *domain, unsigned int irq,
			irq_hw_number_t hw)
{
	irq_set_chip_and_handler(irq, &lm32_pic_chip, handle_level_irq);
	irq_set_status_flags(irq, IRQ_LEVEL);
	irqd_set_trigger_type(irq_get_irq_data(irq), IRQ_TYPE_LEVEL_HIGH);
	return 0;
}

static const struct irq_domain_ops lm32_pic_domain_ops = {
	.map	= lm32_pic_map,
	.xlate	= irq_domain_xlate_onetwocell,
};

static int __init lm32_pic_init(struct device_node *np,
				struct device_node *parent)
{
	lm32_pic_set_im(0);

	lm32_pic_domain = irq_domain_create_linear(of_fwnode_handle(np),
						   LM32_NR_HWIRQS,
						   &lm32_pic_domain_ops, NULL);
	if (!lm32_pic_domain)
		panic("%pOF: cannot register the interrupt controller\n", np);

	/* also for devices without an interrupt-parent */
	irq_set_default_domain(lm32_pic_domain);
	return 0;
}
IRQCHIP_DECLARE(lm32_pic, "lattice,mico32-pic", lm32_pic_init);

void __init init_IRQ(void)
{
	irqchip_init();
	if (!lm32_pic_domain)
		panic("No lattice,mico32-pic in the device tree\n");
}

int arch_show_interrupts(struct seq_file *p, int prec)
{
	seq_printf(p, "%*s: %10lu\n", prec, "ERR", irq_err_count);
	return 0;
}

asmlinkage __visible noinstr void do_irq(struct pt_regs *regs)
{
	struct pt_regs *old_regs;
	irqentry_state_t state;
	u32 pending;

	/*
	 * Hardware hazard: sometimes an interrupt is taken although it has
	 * just been disabled.  Go back, it stays pending.
	 */
	if (unlikely(regs_irqs_disabled(regs)))
		return;

	state = irqentry_enter(regs);
	instrumentation_begin();
	irq_enter_rcu();
	old_regs = set_irq_regs(regs);

	pending = lm32_pic_ip() & lm32_pic_im();
	if (unlikely(!pending))
		irq_err_count++;
	while (pending) {
		generic_handle_domain_irq(lm32_pic_domain, __ffs(pending));
		pending = lm32_pic_ip() & lm32_pic_im();
	}

	set_irq_regs(old_regs);
	irq_exit_rcu();
	instrumentation_end();
	irqentry_exit(regs, state);
}
