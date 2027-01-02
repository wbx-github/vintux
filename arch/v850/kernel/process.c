// SPDX-License-Identifier: GPL-2.0
/*
 * Arch-dependent process handling
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#include <linux/cpu.h>
#include <linux/export.h>
#include <linux/kernel.h>
#include <linux/pm.h>
#include <linux/ptrace.h>
#include <linux/sched.h>
#include <linux/sched/debug.h>
#include <linux/sched/task.h>
#include <linux/sched/task_stack.h>
#include <linux/string.h>

#include <asm/entry.h>

asmlinkage void ret_from_fork(void);

/* see __switch_to() */
struct switch_frame {
	unsigned long r2;
	unsigned long r20_r29[10];
	unsigned long lp;
};

void (*pm_power_off)(void);
EXPORT_SYMBOL(pm_power_off);

/* halt is left with an interrupt, even if they are disabled. */
void arch_cpu_idle(void)
{
	__asm__ __volatile__("halt; nop; nop; nop; nop; nop" : : : "memory");
	raw_local_irq_enable();
	raw_local_irq_disable();
}

void flush_thread(void)
{
}

int copy_thread(struct task_struct *p, const struct kernel_clone_args *args)
{
	struct pt_regs *childregs = task_pt_regs(p);
	struct switch_frame *frame;

	BUILD_BUG_ON(sizeof(*frame) != SWITCH_FRAME_SIZE);

	/*
	 * There are two frames on the new kernel stack: a state-save-frame,
	 * and the one of __switch_to(), which returns to ret_from_fork.
	 */
	frame = (void *)childregs - STATE_SAVE_PT_OFFSET;
	frame--;
	memset(frame, 0, sizeof(*frame));
	frame->lp = (unsigned long)ret_from_fork;

	if (unlikely(args->fn)) {
		memset(childregs, 0, sizeof(*childregs));
		childregs->kernel_mode = 1;
		PT_REGS_SET_SYSCALL(childregs, -1);
		frame->r20_r29[0] = (unsigned long)args->fn;
		frame->r20_r29[1] = (unsigned long)args->fn_arg;
	} else {
		*childregs = *current_pt_regs();
		childregs->gpr[GPR_RVAL] = 0;
		if (args->stack)
			childregs->gpr[GPR_SP] = args->stack;
	}

	p->thread.ksp = (unsigned long)frame;
	return 0;
}

/* There are no frame pointers, only the caller of __switch_to() is known. */
unsigned long __get_wchan(struct task_struct *p)
{
	unsigned long *sp = (unsigned long *)p->thread.ksp;
	unsigned long *end = (unsigned long *)task_pt_regs(p);

	for (; sp < end; sp++)
		if (__kernel_text_address(*sp) && !in_sched_functions(*sp))
			return *sp;
	return 0;
}
