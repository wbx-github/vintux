// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2004-2007 Atmel Corporation
 */
#include <linux/clk.h>
#include <linux/clockchips.h>
#include <linux/clocksource.h>
#include <linux/cpu.h>
#include <linux/delay.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/of.h>
#include <linux/of_clk.h>
#include <linux/of_irq.h>
#include <linux/sched_clock.h>

#include <asm/processor.h>
#include <asm/sysreg.h>

static bool disable_cpu_idle_poll;

static u64 read_cycle_count(struct clocksource *cs)
{
	return sysreg_read(COUNT);
}

static u64 notrace avr32_sched_clock_read(void)
{
	return sysreg_read(COUNT);
}

/*
 * The architectural cycle count registers are a fine clocksource unless
 * the system idle loop use sleep states like "idle":  the CPU cycles
 * measured by COUNT (and COMPARE) don't happen during sleep states.
 * Their duration also changes if cpufreq changes the CPU clock rate.
 * So we rate the clocksource using COUNT as very low quality.
 */
static struct clocksource counter = {
	.name		= "avr32_counter",
	.rating		= 50,
	.read		= read_cycle_count,
	.mask		= CLOCKSOURCE_MASK(32),
	.flags		= CLOCK_SOURCE_IS_CONTINUOUS,
};

static irqreturn_t timer_interrupt(int irq, void *dev_id)
{
	struct clock_event_device *evdev = dev_id;

	if (unlikely(!(intc_get_pending(0) & 1)))
		return IRQ_NONE;

	/*
	 * Disable the interrupt until the clockevent subsystem
	 * reprograms it.
	 */
	sysreg_write(COMPARE, 0);

	evdev->event_handler(evdev);
	return IRQ_HANDLED;
}

static int comparator_next_event(unsigned long delta,
				 struct clock_event_device *evdev)
{
	unsigned long flags, next;
	int ret = 0;

	raw_local_irq_save(flags);

	next = (sysreg_read(COUNT) + delta) ? : 1;
	sysreg_write(COMPARE, next);

	/* missed, unless there already is the interrupt */
	if ((long)(sysreg_read(COUNT) - next) >= 0 &&
	    !(intc_get_pending(0) & 1))
		ret = -ETIME;

	raw_local_irq_restore(flags);

	return ret;
}

static int comparator_shutdown(struct clock_event_device *evdev)
{
	sysreg_write(COMPARE, 0);

	if (disable_cpu_idle_poll) {
		disable_cpu_idle_poll = false;
		/*
		 * Only disable idle poll if we have forced that
		 * in a previous call.
		 */
		cpu_idle_poll_ctrl(false);
	}
	return 0;
}

static int comparator_set_oneshot(struct clock_event_device *evdev)
{
	/*
	 * If we're using the COUNT and COMPARE registers we
	 * need to force idle poll.
	 */
	if (!disable_cpu_idle_poll) {
		disable_cpu_idle_poll = true;
		cpu_idle_poll_ctrl(true);
	}

	return 0;
}

static struct clock_event_device comparator = {
	.name			= "avr32_comparator",
	.features		= CLOCK_EVT_FEAT_ONESHOT,
	.rating			= 50,
	.set_next_event		= comparator_next_event,
	.set_state_shutdown	= comparator_shutdown,
	.set_state_oneshot	= comparator_set_oneshot,
	.tick_resume		= comparator_set_oneshot,
};

static int __init comparator_init(struct device_node *np)
{
	unsigned long counter_hz = boot_cpu_data.clk_rate;
	int irq, ret;

	irq = irq_of_parse_and_map(np, 0);
	if (!irq)
		return -EINVAL;

	ret = clocksource_register_hz(&counter, counter_hz);
	if (ret)
		return ret;

	sched_clock_register(avr32_sched_clock_read, 32, counter_hz);

	sysreg_write(COMPARE, 0);

	/* the performance counters have the same interrupt */
	ret = request_irq(irq, timer_interrupt, IRQF_TIMER | IRQF_SHARED,
			  comparator.name, &comparator);
	if (ret)
		return ret;

	comparator.cpumask = cpumask_of(0);
	clockevents_config_and_register(&comparator, counter_hz, 50,
					0x7fffffff);

	pr_info("%s: %lu.%03lu MHz\n", comparator.name,
		((counter_hz + 500) / 1000) / 1000,
		((counter_hz + 500) / 1000) % 1000);
	return 0;
}
TIMER_OF_DECLARE(avr32_comparator, "atmel,avr32-comparator", comparator_init);

/* The rate of the CPU, which is also the one of COUNT and of the delay loop */
static void __init cpu_clk_init(void)
{
	struct device_node *np = of_get_cpu_node(0, NULL);
	struct clk *clk = of_clk_get(np, 0);
	int ret;

	of_node_put(np);
	if (IS_ERR(clk))
		panic("Unable to get CPU clock: %ld\n", PTR_ERR(clk));

	ret = clk_prepare_enable(clk);
	if (ret)
		panic("Unable to enable CPU clock: %d\n", ret);

	boot_cpu_data.clk = clk;
	boot_cpu_data.clk_rate = clk_get_rate(clk);
	if (!boot_cpu_data.clk_rate)
		panic("The CPU clock has no rate\n");

	loops_per_jiffy = lpj_fine = boot_cpu_data.clk_rate / HZ;

	pr_info("CPU: Running at %lu.%03lu MHz\n",
		((boot_cpu_data.clk_rate + 500) / 1000) / 1000,
		((boot_cpu_data.clk_rate + 500) / 1000) % 1000);
}

void __init time_init(void)
{
	of_clk_init(NULL);
	cpu_clk_init();
	timer_probe();
}
