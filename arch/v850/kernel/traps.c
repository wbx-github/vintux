// SPDX-License-Identifier: GPL-2.0
/*
 * Exceptions, and printing of the processor state
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#include <linux/bug.h>
#include <linux/cpu.h>
#include <linux/hardirq.h>
#include <linux/kallsyms.h>
#include <linux/kernel.h>
#include <linux/ptrace.h>
#include <linux/sched.h>
#include <linux/sched/debug.h>
#include <linux/sched/signal.h>
#include <linux/sched/task_stack.h>
#include <linux/uaccess.h>

#include <asm/traps.h>

#define DBTRAP_INSN	0xf840

void show_regs(struct pt_regs *regs)
{
	int i;

	show_regs_print_info(KERN_DEFAULT);

	pr_info("  pc %08lx  psw %08lx  %s mode\n", regs->pc, regs->psw,
		user_mode(regs) ? "user" : "kernel");
	if (!user_mode(regs))
		pr_info("  pc: %pS  lp: %pS\n", (void *)regs->pc,
			(void *)regs->gpr[GPR_LP]);
	pr_info("ctpc %08lx ctpsw %08lx ctbp %08lx\n",
		regs->ctpc, regs->ctpsw, regs->ctbp);

	for (i = 0; i < NUM_GPRS; i += 4)
		pr_info(" r%02d %08lx %08lx %08lx %08lx\n", i, regs->gpr[i],
			regs->gpr[i + 1], regs->gpr[i + 2], regs->gpr[i + 3]);
}

/*
 * There is no frame pointer, print everything on the stack that could be a
 * return address.
 */
void show_stack(struct task_struct *task, unsigned long *sp,
		const char *loglvl)
{
	unsigned long *end;

	if (!task)
		task = current;
	if (!sp) {
		if (task == current)
			sp = (unsigned long *)&end;
		else
			sp = (unsigned long *)task->thread.ksp;
	}

	end = task_stack_page(task) + THREAD_SIZE;
	if (sp < (unsigned long *)task_stack_page(task) || sp >= end)
		return;

	printk("%sCall Trace:\n", loglvl);
	for (; sp < end; sp++)
		if (__kernel_text_address(*sp))
			printk("%s [<%08lx>] %pS\n", loglvl, *sp, (void *)*sp);
}

void __noreturn die(const char *str, struct pt_regs *regs, long err)
{
	static int count;

	oops_enter();
	console_verbose();
	bust_spinlocks(1);
	pr_emerg("%s: %04lx [#%d]\n", str, err & 0xffff, ++count);
	show_regs(regs);
	show_stack(current, (unsigned long *)(regs + 1), KERN_EMERG);
	bust_spinlocks(0);
	add_taint(TAINT_DIE, LOCKDEP_NOW_UNRELIABLE);
	oops_exit();

	if (in_interrupt())
		panic("Fatal exception in interrupt");
	if (panic_on_oops)
		panic("Fatal exception");
	make_task_dead(SIGSEGV);
}

/* A trap instruction that is not used for system calls. */
asmlinkage void do_trap(unsigned int nr, struct pt_regs *regs)
{
	if (!user_mode(regs))
		die("unexpected trap", regs, nr);

	force_sig_fault(SIGILL, ILL_ILLTRP, (void __user *)(regs->pc - 4));
}

/* An illegal instruction, or the dbtrap instruction. */
asmlinkage void do_dbtrap(struct pt_regs *regs)
{
	/* DBPC is behind the instruction */
	u16 insn;

	if (!user_mode(regs))
		die("illegal instruction", regs, 0);

	local_irq_enable();
	if (get_user(insn, (u16 __user *)(regs->pc - 2)))
		insn = 0;
	if (insn == DBTRAP_INSN)
		force_sig_fault(SIGTRAP, TRAP_BRKPT,
				(void __user *)(regs->pc - 2));
	else
		/* DBPC is also behind an illegal instruction, it has 32 bits */
		force_sig_fault(SIGILL, ILL_ILLOPC,
				(void __user *)(regs->pc - 4));
}

asmlinkage void do_nmi(unsigned int nr, struct pt_regs *regs)
{
	nmi_enter();
	show_regs(regs);
	nmi_panic(regs, "NMI");
	for (;;)
		;
}

void __init trap_init(void)
{
}
