// SPDX-License-Identifier: GPL-2.0
/*
 *  linux/arch/cris/traps.c
 *
 *  Here we handle the break vectors not used by the system call
 *  mechanism, as well as some general stack/register dumping
 *  things.
 *
 *  Copyright (C) 2000-2007 Axis Communications AB
 *
 *  Authors:   Bjorn Wesen
 *             Hans-Peter Nilsson
 *
 */

#include <linux/init.h>
#include <linux/module.h>
#include <linux/utsname.h>
#include <linux/sched/debug.h>
#include <linux/extable.h>
#include <linux/panic.h>
#include <linux/sched/task.h>
#include <linux/pgtable.h>
#include <linux/uaccess.h>
#include <arch/system.h>
#include <asm/traps.h>


static int kstack_depth_to_print = 24;

/* /proc/sys/debug/exception-trace */
int show_unhandled_signals = 1;

void (*nmi_handler)(struct pt_regs *);

static void show_trace(unsigned long *stack, const char *loglvl)
{
	unsigned long addr;

	printk("%sCall Trace:\n", loglvl);

	/*
	 * There is no frame pointer to follow, so print everything on the
	 * stack that may be a return address.
	 */
	for (; ((long)stack & (THREAD_SIZE - 1)) != 0; stack++) {
		if (get_kernel_nofault(addr, stack))
			break;
		/* bit 0 may be set (delay slot) */
		if (kernel_text_address(addr & ~1UL))
			printk("%s [<%08lx>] %pS\n", loglvl, addr,
			       (void *)addr);
	}
}

void show_stack(struct task_struct *task, unsigned long *sp, const char *loglvl)
{
	unsigned long *stack, addr;
	int i;

	if (sp == NULL) {
		if (task && task != current)
			sp = (unsigned long *)task->thread.ksp;
		else
			sp = (unsigned long *)rdsp();
	}

	stack = sp;

	printk("%sStack from %08lx:", loglvl, (unsigned long)stack);
	for (i = 0; i < kstack_depth_to_print; i++) {
		if (((long)stack & (THREAD_SIZE - 1)) == 0)
			break;
		if ((i % 8) == 0)
			printk("%s       ", loglvl);
		if (get_kernel_nofault(addr, stack)) {
			pr_cont(" (bad address)");
			break;
		}
		stack++;
		pr_cont(" %08lx", addr);
	}
	pr_cont("\n");
	show_trace(sp, loglvl);
}

void set_nmi_handler(void (*handler)(struct pt_regs *))
{
	nmi_handler = handler;
	arch_enable_nmi();
}

#ifdef CONFIG_DEBUG_NMI_OOPS
void oops_nmi_handler(struct pt_regs *regs)
{
	stop_watchdog();
	oops_in_progress = 1;
	pr_err("NMI!\n");
	show_registers(regs);
	oops_in_progress = 0;
	oops_exit();
	pr_err("\n"); /* Flush mtdoops.  */
}

static int __init oops_nmi_register(void)
{
	set_nmi_handler(oops_nmi_handler);
	return 0;
}

__initcall(oops_nmi_register);

#endif

/*
 * This gets called from entry.S when the watchdog has bitten. Show something
 * similar to an Oops dump, and if the kernel is configured to be a nice
 * doggy, then halt instead of reboot.
 */
void watchdog_bite_hook(struct pt_regs *regs)
{
#ifdef CONFIG_ETRAX_WATCHDOG_NICE_DOGGY
	local_irq_disable();
	stop_watchdog();
	show_registers(regs);

	while (1)
		; /* Do nothing. */
#else
	show_registers(regs);
#endif
}

/* This is normally the Oops function. */
void die_if_kernel(const char *str, struct pt_regs *regs, long err)
{
	if (user_mode(regs))
		return;

#ifdef CONFIG_ETRAX_WATCHDOG_NICE_DOGGY
	/*
	 * This printout might take too long and could trigger
	 * the watchdog normally. If NICE_DOGGY is set, simply
	 * stop the watchdog during the printout.
	 */
	stop_watchdog();
#endif

	oops_enter();
	handle_BUG(regs);

	pr_err("Linux %s %s\n", utsname()->release, utsname()->version);
	pr_err("%s: %04lx\n", str, err & 0xffff);

	show_registers(regs);

	oops_exit();
	oops_in_progress = 0;
	pr_err("\n"); /* Flush mtdoops.  */

#ifdef CONFIG_ETRAX_WATCHDOG_NICE_DOGGY
	reset_watchdog();
#endif
	add_taint(TAINT_DIE, LOCKDEP_NOW_UNRELIABLE);
	if (in_interrupt())
		panic("Fatal exception in interrupt");
	if (panic_on_oops)
		panic("Fatal exception");
	make_task_dead(SIGSEGV);
}
