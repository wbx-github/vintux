// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * (C) Copyright 2007
 *     Theobroma Systems <www.theobroma-systems.com>
 *
 * Exceptions and system calls, called from entry.S with interrupts off.
 */

#include <linux/entry-common.h>
#include <linux/init.h>
#include <linux/kallsyms.h>
#include <linux/kdebug.h>
#include <linux/linkage.h>
#include <linux/ptrace.h>
#include <linux/sched.h>
#include <linux/sched/debug.h>
#include <linux/sched/signal.h>
#include <linux/sched/task_stack.h>
#include <linux/signal.h>

#include <asm/syscall.h>
#include <asm/unistd.h>

extern char exception_vectors[];

asmlinkage void do_exception(struct pt_regs *regs, unsigned long vec);
asmlinkage void do_syscall(struct pt_regs *regs);

void __init trap_init(void)
{
	asm volatile("wcsr	EBA, %0" : : "r" (exception_vectors));
	/* the breakpoint and watchpoint exceptions have their own base */
	if (!IS_ENABLED(CONFIG_LM32_HW_JTAG))
		asm volatile("wcsr	DEBA, %0" : : "r" (exception_vectors));
}

void show_stack(struct task_struct *task, unsigned long *sp, const char *loglvl)
{
	unsigned long *end, *p;
	int i;

	if (!task)
		task = current;
	if (!sp) {
		if (task == current)
			asm volatile("mv	%0, sp" : "=r" (sp));
		else
			sp = (unsigned long *)task->thread.ksp;
	}

	if (!try_get_task_stack(task))
		return;

	end = task_stack_page(task) + THREAD_SIZE;
	if ((void *)sp < task_stack_page(task) || sp >= end)
		goto out;

	printk("%sStack from %p:", loglvl, sp);
	for (i = 0, p = sp; i < 48 && p < end; i++, p++) {
		if (i % 8 == 0)
			printk("%s      ", loglvl);
		pr_cont(" %08lx", *p);
	}
	pr_cont("\n");

	/*
	 * There are no frame pointers: print everything that may be a
	 * return address.
	 */
	printk("%sCall Trace (guessed):\n", loglvl);
	for (p = sp; p < end; p++)
		if (__kernel_text_address(*p))
			printk("%s [<%08lx>] %pS\n", loglvl, *p, (void *)*p);
out:
	put_task_stack(task);
}

static void __noreturn die(const char *str, struct pt_regs *regs)
{
	static int die_counter;

	oops_enter();
	console_verbose();
	bust_spinlocks(1);

	pr_emerg("Oops: %s [#%d]\n", str, ++die_counter);
	print_modules();
	show_regs(regs);
	show_stack(NULL, (unsigned long *)regs->sp, KERN_EMERG);

	bust_spinlocks(0);
	add_taint(TAINT_DIE, LOCKDEP_NOW_UNRELIABLE);
	oops_exit();

	if (in_interrupt())
		panic("Fatal exception in interrupt");
	if (panic_on_oops)
		panic("Fatal exception");
	make_task_dead(SIGSEGV);
}

asmlinkage __visible noinstr void do_exception(struct pt_regs *regs,
					       unsigned long vec)
{
	static const struct {
		const char *name;
		int sig, code;
	} exceptions[] = {
		{ "Jump to the reset vector",	SIGSEGV, SEGV_MAPERR },
		{ "Breakpoint",			SIGTRAP, TRAP_BRKPT },
		{ "Instruction bus error",	SIGILL,	 ILL_ILLADR },
		{ "Watchpoint",			SIGTRAP, TRAP_HWBKPT },
		{ "Data bus error",		SIGSEGV, SEGV_MAPERR },
		{ "Divide by zero",		SIGFPE,	 FPE_INTDIV },
	};
	irqentry_state_t state;

	if (vec == 1 || vec == 3) {
		/*
		 * The debug exceptions save the pc and IE in other places.
		 * We always return with eret.
		 */
		regs->ea = regs->ba;
		regs->ie = regs->ie & LM32_IE_BIE ? LM32_IE_EIE : 0;
	}

	state = irqentry_enter(regs);
	instrumentation_begin();

	if (user_mode(regs)) {
		local_irq_enable();
		force_sig_fault(exceptions[vec].sig, exceptions[vec].code,
				(void __user *)regs->ea);
		local_irq_disable();
	} else {
		die(exceptions[vec].name, regs);
	}

	instrumentation_end();
	irqentry_exit(regs, state);
}

asmlinkage __visible noinstr void do_syscall(struct pt_regs *regs)
{
	unsigned long nr = regs->r8;

	if (unlikely(!user_mode(regs))) {
		irqentry_enter(regs);
		instrumentation_begin();
		die("System call from the kernel", regs);
	}

	regs->ea += 4;			/* continue after the scall */
	regs->orig_r1 = regs->r1;
	regs->syscallno = nr;
	regs->r1 = -ENOSYS;

	nr = syscall_enter_from_user_mode(regs, nr);

	instrumentation_begin();
	if (likely(nr < NR_syscalls)) {
		syscall_fn_t fn = sys_call_table[nr];

		regs->r1 = fn(regs->orig_r1, regs->r2, regs->r3,
			      regs->r4, regs->r5, regs->r6);
	}
	instrumentation_end();

	syscall_exit_to_user_mode(regs);
}
