// SPDX-License-Identifier: GPL-2.0
/*
 * Machine-specific stuff for the GDB V850E simulator
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#include <linux/clockchips.h>
#include <linux/clocksource.h>
#include <linux/console.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/reboot.h>
#include <linux/sched_clock.h>
#include <linux/timekeeping.h>

#include <asm/machdep.h>
#include <asm/simsyscall.h>

#define SIM_TIMER_IRQ	0

/*
 * The simulator has no interrupt controller: interrupts can't be masked, and
 * there is nothing to acknowledge.
 */
static void sim_irq_nop(struct irq_data *d)
{
}

static struct irq_chip sim_irq_chip = {
	.name		= "SIM",
	.irq_mask	= sim_irq_nop,
	.irq_unmask	= sim_irq_nop,
};

void __init mach_init_irqs(void)
{
	unsigned int irq;

	for (irq = 0; irq < NUM_CPU_IRQS; irq++)
		irq_set_chip_and_handler(irq, &sim_irq_chip,
					 handle_simple_irq);
}

static void sim_gettimeofday(long *tv)
{
	long tz[2];

	tv[0] = tv[1] = 0;
	V850_SIM_SYSCALL(gettimeofday, tv, tz, 0);
}

/*
 * The simulator only has the time of day of the host, which can be set back.
 * Do not let the clock do that.
 */
static u64 notrace sim_clock_read(void)
{
	static u64 last, offset;
	unsigned long flags;
	long tv[2];
	u64 now;

	raw_local_irq_save(flags);
	sim_gettimeofday(tv);
	now = mul_u32_u32(tv[0], USEC_PER_SEC) + tv[1] + offset;
	if (now < last) {
		offset += last - now;
		now = last;
	}
	last = now;
	raw_local_irq_restore(flags);

	return now;
}

unsigned long mach_clock_usecs(void)
{
	return sim_clock_read();
}

static u64 sim_clocksource_read(struct clocksource *cs)
{
	return sim_clock_read();
}

static struct clocksource sim_clocksource = {
	.name	= "sim",
	.rating	= 300,
	.read	= sim_clocksource_read,
	.mask	= CLOCKSOURCE_MASK(64),
	.flags	= CLOCK_SOURCE_IS_CONTINUOUS,
};

/* The rate of the timer is fixed. */
static struct clock_event_device sim_clockevent = {
	.name		= "sim",
	.features	= CLOCK_EVT_FEAT_PERIODIC,
	.rating		= 200,
	.irq		= SIM_TIMER_IRQ,
};

static irqreturn_t sim_timer_interrupt(int irq, void *dev_id)
{
	struct clock_event_device *evt = dev_id;

	if (evt->event_handler)
		evt->event_handler(evt);
	return IRQ_HANDLED;
}

void __init mach_time_init(void)
{
	sched_clock_register(sim_clock_read, 64, USEC_PER_SEC);
	clocksource_register_hz(&sim_clocksource, USEC_PER_SEC);

	sim_clockevent.cpumask = cpumask_of(0);
	if (request_irq(SIM_TIMER_IRQ, sim_timer_interrupt, IRQF_TIMER,
			"timer", &sim_clockevent))
		panic("Could not request the timer interrupt");
	clockevents_config_and_register(&sim_clockevent, HZ, 1, 1);
}

void read_persistent_clock64(struct timespec64 *ts)
{
	long tv[2];

	sim_gettimeofday(tv);
	ts->tv_sec = (u32)tv[0];
	ts->tv_nsec = tv[1] * NSEC_PER_USEC;
}

static void __noreturn sim_exit(int status)
{
	local_irq_disable();
	V850_SIM_SYSCALL(exit, status, 0, 0);
	for (;;)
		;
}

/* There is no way to start again, exit from the simulator in any case. */
void machine_restart(char *cmd)
{
	do_kernel_restart(cmd);
	sim_exit(0);
}

void machine_halt(void)
{
	sim_exit(0);
}

void machine_power_off(void)
{
	do_kernel_power_off();
	sim_exit(0);
}

static void __init sim_early_write(struct console *con, const char *s,
				   unsigned int n)
{
	V850_SIM_SYSCALL(write, 1, s, n);
}

static struct console sim_early_console __initdata = {
	.name	= "simboot",
	.write	= sim_early_write,
	.flags	= CON_PRINTBUFFER | CON_BOOT,
	.index	= -1,
};

void __init mach_early_setup(void)
{
	register_console(&sim_early_console);
}
