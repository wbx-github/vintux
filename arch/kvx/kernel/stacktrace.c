// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2017-2023 Kalray Inc.
 * Author(s): Clement Leger
 *            Vincent Chardon
 */

#include <linux/kallsyms.h>
#include <linux/printk.h>
#include <linux/init.h>
#include <linux/sched/debug.h>
#include <linux/sched/task_stack.h>
#include <linux/stacktrace.h>

#include <asm/stacktrace.h>
#include <asm/ptrace.h>

#define STACK_SLOT_PER_LINE		4
#define STACK_MAX_SLOT_PRINT		(STACK_SLOT_PER_LINE * 8)

static int notrace unwind_frame(struct task_struct *task,
				struct stackframe *frame)
{
	unsigned long fp = frame->fp;

	/* Frame pointer must be aligned on 8 bytes */
	if (fp & 0x7)
		return -EINVAL;

	if (!task)
		task = current;

	if (!on_task_stack(task, fp))
		return -EINVAL;

	frame->fp = READ_ONCE_NOCHECK(*(unsigned long *)(fp));
	frame->ra = READ_ONCE_NOCHECK(*(unsigned long *)(fp + 8));

	/*
	 * When starting, we set the frame pointer to 0, hence end of
	 * frame linked list is signal by that
	 */
	if (!frame->fp)
		return -EINVAL;

	return 0;
}

void notrace walk_stackframe(struct task_struct *task, struct stackframe *frame,
			     bool (*fn)(unsigned long, void *), void *arg)
{
	unsigned long addr;
	int ret;

	while (1) {
		addr = frame->ra;

		if (fn(addr, arg))
			break;

		ret = unwind_frame(task, frame);
		if (ret)
			break;
	}
}

struct stackwalk_data {
	stack_trace_consume_fn consume_entry;
	void *cookie;
};

static bool notrace consume_stack_addr(unsigned long pc, void *arg)
{
	struct stackwalk_data *data = arg;

	return !data->consume_entry(data->cookie, pc);
}

noinline notrace void arch_stack_walk(stack_trace_consume_fn consume_entry,
				      void *cookie, struct task_struct *task,
				      struct pt_regs *regs)
{
	struct stackwalk_data data = {
		.consume_entry = consume_entry,
		.cookie = cookie,
	};
	struct stackframe frame;

	if (regs) {
		if (user_mode(regs))
			return;
		start_stackframe(&frame, regs->fp, regs->spc);
	} else if (task == current) {
		/* Start directly from the caller */
		start_stackframe(&frame,
				 (unsigned long) __builtin_frame_address(0), 0);
		if (unwind_frame(task, &frame))
			return;
	} else {
		/* Task blocked in __switch_to */
		start_stackframe(&frame,
				 thread_saved_reg(task, fp),
				 thread_saved_reg(task, ra));
	}

	walk_stackframe(task, &frame, consume_stack_addr, &data);
}

struct print_pc_data {
	const char *loglvl;
	unsigned long skip;
};

static bool print_pc(unsigned long pc, void *arg)
{
	struct print_pc_data *data = arg;

	if (data->skip == 0)
		print_ip_sym(data->loglvl, pc);
	else
		data->skip--;

	return false;
}

void show_stacktrace(struct task_struct *task, struct pt_regs *regs,
		     const char *loglvl)
{
	struct stackframe frame;
	struct print_pc_data data = { .loglvl = loglvl };

	/* Obviously, we can't backtrace on usermode ! */
	if (regs && user_mode(regs))
		return;

	if (!task)
		task = current;

	if (!try_get_task_stack(task))
		return;

	if (regs) {
		start_stackframe(&frame, regs->fp, regs->spc);
	} else if (task == current) {
		/* Skip current function and caller */
		data.skip = 2;
		start_stackframe(&frame,
				 (unsigned long) __builtin_frame_address(0),
				 (unsigned long) show_stacktrace);
	} else {
		/* task blocked in __switch_to */
		start_stackframe(&frame,
				 thread_saved_reg(task, fp),
				 thread_saved_reg(task, ra));
	}

	printk("%sCall Trace:\n", loglvl);
	walk_stackframe(task, &frame, print_pc, &data);

	put_task_stack(task);
}

/*
 * If show_stack is called with a non-null task, then the task will have been
 * claimed with try_get_task_stack by the caller. If task is NULL or current
 * then there is no need to get task stack since it's our current stack...
 */
void show_stack(struct task_struct *task, unsigned long *sp, const char *loglvl)
{
	int i = 0;

	if (!sp) {
		if (task && task != current)
			sp = (unsigned long *) thread_saved_reg(task, sp);
		else
			sp = (unsigned long *) get_current_sp();
	}

	printk("%sStack dump (@%p):\n", loglvl, sp);
	for (i = 0; i < STACK_MAX_SLOT_PRINT; i++) {
		if (kstack_end(sp))
			break;

		if (i && (i % STACK_SLOT_PER_LINE) == 0)
			pr_cont("\n\t");

		pr_cont("%016lx ", *sp++);
	}
	pr_cont("\n");

	show_stacktrace(task, NULL, loglvl);
}
