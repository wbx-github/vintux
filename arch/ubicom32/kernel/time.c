// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/kernel/time.c
 *	Initialize the timer list and start the appropriate timers.
 *
 * (C) Copyright 2009, Ubicom, Inc.
 * Copyright (C) 1991, 1992, 1995  Linus Torvalds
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

#include <linux/clockchips.h>
#include <linux/clocksource.h>
#include <linux/export.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/kernel.h>
#include <linux/sched_clock.h>
#include <linux/timex.h>

#include <asm/pic.h>
#include <asm/processor.h>
#include <asm/thread.h>

/*
 * All timers compare a register with sysval, a counter of 32 bits that runs at
 * the frequency of the core.
 */

/* a bit is set for each timer that is available */
static unsigned int timers;

/* cycles per tick in periodic mode */
static unsigned int timer_period;

/*
 * timer_set()
 *	Init the timer to interrupt after the given number of cycles.
 */
void timer_set(int timervector, unsigned int cycles)
{
	int idx = UBICOM32_VECTOR_TO_TIMER_INDEX(timervector);

	UBICOM32_IO_TIMER->syscom[idx] = UBICOM32_IO_TIMER->sysval + cycles;
	pic_enable_vector(timervector);
}

int timer_alloc(void)
{
	unsigned int bit;

	if (!timers) {
		pr_warn("no more free timers\n");
		return -1;
	}
	bit = __ffs(timers);
	timers &= ~(1 << bit);
	return bit + TIMER_INT(0);
}

void timer_free(int interrupt)
{
	unsigned int bit = interrupt - TIMER_INT(0);

	BUG_ON(timers & (1 << bit));
	timers |= 1 << bit;
}

static u64 notrace sysval_read(struct clocksource *cs)
{
	return UBICOM32_IO_TIMER->sysval;
}

static u64 notrace sysval_sched_clock_read(void)
{
	return UBICOM32_IO_TIMER->sysval;
}

static struct clocksource sysval_clocksource = {
	.name	= "sysval",
	.rating	= 400,
	.read	= sysval_read,
	.flags	= CLOCK_SOURCE_IS_CONTINUOUS,
	.mask	= CLOCKSOURCE_MASK(32),
};

static int timer_set_next_event(unsigned long cycles,
				struct clock_event_device *dev)
{
	timer_set(dev->irq, cycles);
	return 0;
}

static int timer_stop(struct clock_event_device *dev)
{
	pic_disable_vector(dev->irq);
	return 0;
}

static int timer_set_periodic(struct clock_event_device *dev)
{
	timer_set(dev->irq, timer_period);
	return 0;
}

static struct clock_event_device timer_clockevent = {
	.name			= "timer",
	.rating			= 400,
	.features		= CLOCK_EVT_FEAT_PERIODIC |
				  CLOCK_EVT_FEAT_ONESHOT,
	.set_next_event		= timer_set_next_event,
	.set_state_periodic	= timer_set_periodic,
	.set_state_oneshot	= timer_stop,
	.set_state_shutdown	= timer_stop,
};

static irqreturn_t timer_interrupt(int irq, void *dev_id)
{
	struct clock_event_device *dev = dev_id;

	if (clockevent_state_periodic(dev)) {
		int idx = UBICOM32_VECTOR_TO_TIMER_INDEX(irq);
		u32 next = UBICOM32_IO_TIMER->syscom[idx];

		/* skip lost ticks, the clocksource accounts for them */
		do {
			next += timer_period;
			UBICOM32_IO_TIMER->syscom[idx] = next;
		} while ((s32)(next - UBICOM32_IO_TIMER->sysval) <= 0);
	} else {
		pic_disable_vector(irq);
	}

	dev->event_handler(dev);
	return IRQ_HANDLED;
}

void __init time_init(void)
{
	unsigned int frequency = processor_frequency();
	int irq;

	if (frequency == 0)
		frequency = CLOCK_TICK_RATE;
	timer_period = DIV_ROUND_CLOSEST(frequency, HZ);

	timers = processor_timers();
	irq = timer_alloc();
	if (irq < 0)
		panic("no timer is available for Linux");

	clocksource_register_hz(&sysval_clocksource, frequency);
	sched_clock_register(sysval_sched_clock_read, 32, frequency);

	timer_clockevent.irq = irq;
	timer_clockevent.cpumask = cpumask_of(0);
	if (request_irq(irq, timer_interrupt, IRQF_TIMER, "timer",
			&timer_clockevent))
		panic("unable to request the timer interrupt");
	clockevents_config_and_register(&timer_clockevent, frequency, 0x1000,
					0x7fffffff);
}
