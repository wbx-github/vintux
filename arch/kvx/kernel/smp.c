// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2017-2024 Kalray Inc.
 * Author(s): Clement Leger
 *            Jonathan Borne
 */

#include <linux/smp.h>
#include <linux/cpu.h>
#include <linux/delay.h>
#include <linux/of_irq.h>
#include <linux/cpumask.h>
#include <linux/irq_work.h>
#include <linux/mm_types.h>
#include <linux/interrupt.h>
#include <linux/time64.h>

#include <asm/processor.h>
#include <asm/tlbflush.h>

static void (*smp_cross_call)(const struct cpumask *, unsigned int) __ro_after_init;

enum ipi_message_type {
	IPI_RESCHEDULE,
	IPI_CALL_FUNC,
	IPI_IRQ_WORK,
	IPI_CPU_STOP,
	IPI_MAX
};

void __init set_smp_cross_call(void (*fn)(const struct cpumask *, unsigned int))
{
	smp_cross_call = fn;
}

static void send_ipi_message(const struct cpumask *mask,
			     enum ipi_message_type operation)
{
	if (!smp_cross_call)
		panic("ipi controller init failed\n");
	smp_cross_call(mask, (unsigned int)operation);
}

void arch_send_call_function_ipi_mask(struct cpumask *mask)
{
	send_ipi_message(mask, IPI_CALL_FUNC);
}

void arch_send_call_function_single_ipi(int cpu)
{
	send_ipi_message(cpumask_of(cpu), IPI_CALL_FUNC);
}

#ifdef CONFIG_IRQ_WORK
bool arch_irq_work_has_interrupt(void)
{
	return smp_cross_call != NULL;
}

void arch_irq_work_raise(void)
{
	if (!arch_irq_work_has_interrupt())
		return;

	send_ipi_message(cpumask_of(smp_processor_id()), IPI_IRQ_WORK);
}
#endif

static void __noreturn ipi_cpu_stop(unsigned int cpu)
{
	set_cpu_online(cpu, false);
	local_irq_disable();

	while (1)
		local_cpu_stop();
}

/*
 * This can be called with interrupts disabled, for instance by panic() or by
 * the reboot code, so smp_call_function() can't be used.
 */
void smp_send_stop(void)
{
	unsigned long timeout = USEC_PER_SEC;
	struct cpumask targets;

	/* Too early to have other CPUs running */
	if (!smp_cross_call)
		return;

	cpumask_copy(&targets, cpu_online_mask);
	cpumask_clear_cpu(smp_processor_id(), &targets);
	if (cpumask_empty(&targets))
		return;

	send_ipi_message(&targets, IPI_CPU_STOP);

	/* Wait up to one second for the other CPUs to stop */
	while (num_online_cpus() > 1 && timeout--)
		udelay(1);

	if (num_online_cpus() > 1)
		pr_warn("SMP: failed to stop secondary CPUs %*pbl\n",
			cpumask_pr_args(cpu_online_mask));
}

void arch_smp_send_reschedule(int cpu)
{
	send_ipi_message(cpumask_of(cpu), IPI_RESCHEDULE);
}

void handle_IPI(unsigned long ops)
{
	if (ops & (1 << IPI_RESCHEDULE))
		scheduler_ipi();

	if (ops & (1 << IPI_CALL_FUNC))
		generic_smp_call_function_interrupt();

	if (ops & (1 << IPI_IRQ_WORK))
		irq_work_run();

	if (ops & (1 << IPI_CPU_STOP))
		ipi_cpu_stop(smp_processor_id());

	BUG_ON((ops >> IPI_MAX) != 0);
}
