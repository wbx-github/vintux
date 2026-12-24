// SPDX-License-Identifier: GPL-2.0
/*
 * The LiteX Timer core (timer0) and, if the CPU has it, its cycle counter as
 * clock source.  The timer has 32-bit CSRs, one register per 32-bit word:
 *
 *   0x00 load  0x04 reload  0x08 en  0x0c update_value  0x10 value
 *   0x14 ev_status  0x18 ev_pending  0x1c ev_enable
 *
 * The counter runs down from 'load' while en = 1 and restarts from 'reload'
 * at zero, raising the "zero" event.  reload = 0 gives a one shot.
 */

#include <linux/clockchips.h>
#include <linux/clocksource.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/litex.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/sched_clock.h>

#define TIMER_LOAD		0x00
#define TIMER_RELOAD		0x04
#define TIMER_EN		0x08
#define TIMER_EV_PENDING	0x18
#define TIMER_EV_ENABLE		0x1c

#define TIMER_EV_ZERO		BIT(0)

#define LM32_CFG_CC		BIT(5)	/* the CPU has a cycle counter */

static void __iomem *litex_timer_base __ro_after_init;
static u32 ticks_per_jiffy __ro_after_init;

static void litex_timer_start(u32 load, u32 reload)
{
	litex_write32(litex_timer_base + TIMER_EN, 0);
	litex_write32(litex_timer_base + TIMER_LOAD, load);
	litex_write32(litex_timer_base + TIMER_RELOAD, reload);
	litex_write32(litex_timer_base + TIMER_EV_PENDING, TIMER_EV_ZERO);
	litex_write32(litex_timer_base + TIMER_EN, 1);
}

static int litex_timer_set_periodic(struct clock_event_device *evt)
{
	litex_timer_start(ticks_per_jiffy - 1, ticks_per_jiffy - 1);
	return 0;
}

static int litex_timer_shutdown(struct clock_event_device *evt)
{
	litex_write32(litex_timer_base + TIMER_EN, 0);
	litex_write32(litex_timer_base + TIMER_EV_PENDING, TIMER_EV_ZERO);
	return 0;
}

static int litex_timer_set_next_event(unsigned long ticks,
				      struct clock_event_device *evt)
{
	litex_timer_start(ticks, 0);
	return 0;
}

static struct clock_event_device litex_clockevent = {
	.name			= "litex-timer0",
	.features		= CLOCK_EVT_FEAT_PERIODIC,
	.rating			= 200,
	.set_next_event		= litex_timer_set_next_event,
	.set_state_periodic	= litex_timer_set_periodic,
	.set_state_oneshot	= litex_timer_shutdown,
	.set_state_shutdown	= litex_timer_shutdown,
};

static irqreturn_t litex_timer_irq(int irq, void *dev_id)
{
	struct clock_event_device *evt = dev_id;

	litex_write32(litex_timer_base + TIMER_EV_PENDING, TIMER_EV_ZERO);
	evt->event_handler(evt);
	return IRQ_HANDLED;
}

static inline u32 lm32_cycles(void)
{
	u32 cc;

	asm volatile("rcsr	%0, CC" : "=r" (cc));
	return cc;
}

static u64 lm32_cc_read(struct clocksource *cs)
{
	return lm32_cycles();
}

static u64 notrace lm32_sched_clock_read(void)
{
	return lm32_cycles();
}

static struct clocksource lm32_cc_clocksource = {
	.name	= "lm32-cc",
	.rating	= 200,
	.read	= lm32_cc_read,
	.mask	= CLOCKSOURCE_MASK(32),
	.flags	= CLOCK_SOURCE_IS_CONTINUOUS,
};

static bool __init lm32_has_cycle_counter(void)
{
	u32 cfg, start;
	int i;

	asm volatile("rcsr	%0, CFG" : "=r" (cfg));
	if (!(cfg & LM32_CFG_CC))
		return false;

	/* do not trust the bit alone */
	start = lm32_cycles();
	for (i = 0; i < 10; i++)
		if (lm32_cycles() != start)
			return true;
	return false;
}

static int __init litex_timer_init(struct device_node *np)
{
	u32 freq = CONFIG_CPU_CLOCK;
	int irq, ret;

	litex_timer_base = of_iomap(np, 0);
	if (!litex_timer_base)
		return -ENXIO;
	irq = irq_of_parse_and_map(np, 0);
	if (!irq)
		return -EINVAL;
	of_property_read_u32(np, "clock-frequency", &freq);
	ticks_per_jiffy = DIV_ROUND_CLOSEST(freq, HZ);

	if (lm32_has_cycle_counter()) {
		sched_clock_register(lm32_sched_clock_read, 32, freq);
		clocksource_register_hz(&lm32_cc_clocksource, freq);
		/* one shot mode needs a clock source besides jiffies */
		litex_clockevent.features |= CLOCK_EVT_FEAT_ONESHOT;
	} else {
		pr_info("lm32: no cycle counter, using jiffies as clock source\n");
	}

	litex_timer_shutdown(&litex_clockevent);
	ret = request_irq(irq, litex_timer_irq, IRQF_TIMER, "litex-timer0",
			  &litex_clockevent);
	if (ret)
		return ret;
	litex_write32(litex_timer_base + TIMER_EV_ENABLE, TIMER_EV_ZERO);

	litex_clockevent.cpumask = cpumask_of(0);
	litex_clockevent.irq = irq;
	clockevents_config_and_register(&litex_clockevent, freq,
					100, 0x7fffffff);
	return 0;
}
TIMER_OF_DECLARE(litex_timer, "litex,timer", litex_timer_init);
