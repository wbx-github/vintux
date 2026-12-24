// SPDX-License-Identifier: GPL-2.0
/*
 * The Milkymist sysctl core as modelled by QEMU (hw/timer/milkymist-sysctl.c):
 * timer 0 is the clock event device, timer 1 the clock source.  The core also
 * can switch the machine off and reset it.
 *
 * Both timers count up from the counter to the compare register and pulse
 * their interrupt line then; there is nothing to acknowledge.
 */

#include <linux/clockchips.h>
#include <linux/clocksource.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/reboot.h>
#include <linux/sched_clock.h>

#define TIMER0_CONTROL		0x10
#define TIMER0_COMPARE		0x14
#define TIMER0_COUNTER		0x18
#define TIMER1_CONTROL		0x20
#define TIMER1_COMPARE		0x24
#define TIMER1_COUNTER		0x28
#define SYSCTL_ICAP		0x40
#define SYSCTL_CLK_FREQUENCY	0x74
#define SYSCTL_SYSTEM_ID	0x7c

#define CTRL_ENABLE		BIT(0)
#define CTRL_AUTORESTART	BIT(1)

#define ICAP_POWER_OFF		0x0e

static void __iomem *sysctl_base __ro_after_init;
static u32 ticks_per_jiffy __ro_after_init;

static void timer0_start(u32 ticks, u32 flags)
{
	iowrite32be(0, sysctl_base + TIMER0_CONTROL);
	iowrite32be(ticks, sysctl_base + TIMER0_COMPARE);
	iowrite32be(0, sysctl_base + TIMER0_COUNTER);
	iowrite32be(CTRL_ENABLE | flags, sysctl_base + TIMER0_CONTROL);
}

static int milkymist_set_periodic(struct clock_event_device *evt)
{
	timer0_start(ticks_per_jiffy, CTRL_AUTORESTART);
	return 0;
}

static int milkymist_shutdown(struct clock_event_device *evt)
{
	iowrite32be(0, sysctl_base + TIMER0_CONTROL);
	return 0;
}

static int milkymist_set_next_event(unsigned long ticks,
				    struct clock_event_device *evt)
{
	timer0_start(ticks, 0);
	return 0;
}

static struct clock_event_device milkymist_clockevent = {
	.name			= "milkymist-timer0",
	.features		= CLOCK_EVT_FEAT_PERIODIC |
				  CLOCK_EVT_FEAT_ONESHOT,
	.rating			= 200,
	.set_next_event		= milkymist_set_next_event,
	.set_state_periodic	= milkymist_set_periodic,
	.set_state_oneshot	= milkymist_shutdown,
	.set_state_shutdown	= milkymist_shutdown,
};

static irqreturn_t milkymist_timer_irq(int irq, void *dev_id)
{
	struct clock_event_device *evt = dev_id;

	evt->event_handler(evt);
	return IRQ_HANDLED;
}

static u64 milkymist_clocksource_read(struct clocksource *cs)
{
	return ioread32be(sysctl_base + TIMER1_COUNTER);
}

static struct clocksource milkymist_clocksource = {
	.name	= "milkymist-timer1",
	.rating	= 200,
	.read	= milkymist_clocksource_read,
	.mask	= CLOCKSOURCE_MASK(32),
	.flags	= CLOCK_SOURCE_IS_CONTINUOUS,
};

static u64 notrace milkymist_sched_clock_read(void)
{
	return ioread32be(sysctl_base + TIMER1_COUNTER);
}

static int milkymist_power_off(struct sys_off_data *data)
{
	iowrite32be(ICAP_POWER_OFF, sysctl_base + SYSCTL_ICAP);
	return NOTIFY_DONE;
}

static int milkymist_restart(struct sys_off_data *data)
{
	iowrite32be(1, sysctl_base + SYSCTL_SYSTEM_ID);
	return NOTIFY_DONE;
}

static int __init milkymist_sysctl_init(struct device_node *np)
{
	int irq, ret;
	u32 freq;

	sysctl_base = of_iomap(np, 0);
	if (!sysctl_base)
		return -ENXIO;
	irq = irq_of_parse_and_map(np, 0);
	if (!irq)
		return -EINVAL;

	freq = ioread32be(sysctl_base + SYSCTL_CLK_FREQUENCY);
	if (!freq)
		freq = CONFIG_CPU_CLOCK;
	ticks_per_jiffy = DIV_ROUND_CLOSEST(freq, HZ);

	iowrite32be(0, sysctl_base + TIMER1_CONTROL);
	iowrite32be(0xffffffff, sysctl_base + TIMER1_COMPARE);
	iowrite32be(0, sysctl_base + TIMER1_COUNTER);
	iowrite32be(CTRL_ENABLE | CTRL_AUTORESTART,
		    sysctl_base + TIMER1_CONTROL);
	sched_clock_register(milkymist_sched_clock_read, 32, freq);
	clocksource_register_hz(&milkymist_clocksource, freq);

	milkymist_shutdown(&milkymist_clockevent);
	ret = request_irq(irq, milkymist_timer_irq, IRQF_TIMER,
			  "milkymist-timer0", &milkymist_clockevent);
	if (ret)
		return ret;
	milkymist_clockevent.cpumask = cpumask_of(0);
	milkymist_clockevent.irq = irq;
	clockevents_config_and_register(&milkymist_clockevent, freq,
					100, 0x7fffffff);
	return 0;
}
TIMER_OF_DECLARE(milkymist, "milkymist,sysctl", milkymist_sysctl_init);

static int __init milkymist_sys_off_init(void)
{
	if (!sysctl_base)
		return 0;
	register_sys_off_handler(SYS_OFF_MODE_POWER_OFF, SYS_OFF_PRIO_DEFAULT,
				 milkymist_power_off, NULL);
	register_sys_off_handler(SYS_OFF_MODE_RESTART, SYS_OFF_PRIO_DEFAULT,
				 milkymist_restart, NULL);
	return 0;
}
arch_initcall(milkymist_sys_off_init);
