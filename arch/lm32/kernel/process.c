// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * (C) Copyright 2007
 *     Theobroma Systems <www.theobroma-systems.com>
 *
 * This file handles the architecture-dependent parts of process handling.
 */

#include <linux/cpu.h>
#include <linux/entry-common.h>
#include <linux/export.h>
#include <linux/mm.h>
#include <linux/ptrace.h>
#include <linux/reboot.h>
#include <linux/sched.h>
#include <linux/sched/debug.h>
#include <linux/sched/task.h>
#include <linux/sched/task_stack.h>
#include <linux/pm.h>

#include "switch_frame.h"

asmlinkage void ret_from_fork(void);
asmlinkage void lm32_ret_from_fork(struct task_struct *prev, int (*fn)(void *),
				   void *arg, struct pt_regs *regs);

struct task_struct *__current_task __read_mostly = &init_task;
EXPORT_SYMBOL(__current_task);

void (*pm_power_off)(void);
EXPORT_SYMBOL(pm_power_off);

/*
 * The CPU has no wait instruction.  This one does nothing on the hardware,
 * but QEMU stops there until an interrupt is pending, enabled or not.
 */
void arch_cpu_idle(void)
{
	asm volatile("and	r0, r0, r0" : : : "memory");
}

void machine_restart(char *cmd)
{
	do_kernel_restart(cmd);
	pr_emerg("Restart is not possible, system halted\n");
	local_irq_disable();
	for (;;)
		arch_cpu_idle();
}

void machine_halt(void)
{
	local_irq_disable();
	for (;;)
		arch_cpu_idle();
}

void machine_power_off(void)
{
	do_kernel_power_off();
	machine_halt();
}

void show_regs(struct pt_regs *regs)
{
	static const char * const names[] = {
		"r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7",
		"r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15",
		"r16", "r17", "r18", "r19", "r20", "r21", "r22", "r23",
		"r24", "r25", "gp", "fp", "sp", "ra", "ea", "ba"
	};
	unsigned long *reg = (unsigned long *)&regs->user_regs;
	unsigned int i;

	show_regs_print_info(KERN_DEFAULT);

	for (i = 0; i < ARRAY_SIZE(names); i++)
		printk("%s%3s: %08lx", i % 4 ? KERN_CONT " " : KERN_DEFAULT,
		       names[i], reg[i]);
	printk(KERN_DEFAULT " ie: %08lx mode: %s\n", regs->ie,
	       user_mode(regs) ? "user" : "kernel");
	if (!user_mode(regs)) {
		printk(KERN_DEFAULT "PC is at %pS\n", (void *)regs->ea);
		printk(KERN_DEFAULT "RA is at %pS\n", (void *)regs->ra);
	}
}

void flush_thread(void)
{
}

/* no stack unwinding */
unsigned long __get_wchan(struct task_struct *p)
{
	return 0;
}

/*
 * The kernel stack of a new task, from the top:
 *
 *   struct pt_regs		for the return to user mode, task_pt_regs()
 *   struct switch_frame	what __switch_to() restores before it "returns"
 *				to ret_from_fork()
 *
 * As sp points to a free word, it is 4 below the frame that it refers to.
 */
int copy_thread(struct task_struct *p, const struct kernel_clone_args *args)
{
	struct pt_regs *regs = task_pt_regs(p);
	struct switch_frame *sf = (struct switch_frame *)regs - 1;

	memset(sf, 0, sizeof(*sf));
	sf->ra = (unsigned long)ret_from_fork;
	p->thread.ksp = (unsigned long)sf - 4;

	if (unlikely(args->fn)) {
		memset(regs, 0, sizeof(*regs));
		regs->pt_mode = PT_MODE_KERNEL;
		regs->syscallno = NO_SYSCALL;
		sf->r11 = (unsigned long)args->fn;
		sf->r12 = (unsigned long)args->fn_arg;
	} else {
		*regs = *current_pt_regs();
		if (args->stack)
			regs->sp = args->stack;
		regs->r1 = 0;		/* result of clone() in the child */
	}

	return 0;
}

asmlinkage __visible void lm32_ret_from_fork(struct task_struct *prev,
					     int (*fn)(void *), void *arg,
					     struct pt_regs *regs)
{
	schedule_tail(prev);
	if (unlikely(fn))
		fn(arg);
	syscall_exit_to_user_mode(regs);
}

void start_thread(struct pt_regs *regs, unsigned long pc, unsigned long sp)
{
	memset(regs, 0, sizeof(*regs));
	regs->pt_mode = PT_MODE_USER;
	regs->syscallno = NO_SYSCALL;
	regs->ea = pc;
	regs->sp = sp;
	regs->fp = current->mm->start_data;
}
