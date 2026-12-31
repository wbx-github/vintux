// SPDX-License-Identifier: GPL-2.0-only
/*
 * Stack trace management functions
 *
 * Copyright (C) 2007 Atmel Corporation
 */
#include <linux/export.h>
#include <linux/kernel.h>
#include <linux/kallsyms.h>
#include <linux/sched.h>
#include <linux/sched/debug.h>
#include <linux/sched/task_stack.h>
#include <linux/stacktrace.h>

struct stackframe {
	unsigned long lr;
	unsigned long fp;
};

/*
 * Save stack-backtrace addresses into a stack_trace buffer.
 */
void save_stack_trace_tsk(struct task_struct *tsk, struct stack_trace *trace)
{
	unsigned long low, high;
	unsigned long fp;
	struct stackframe *frame;
	int skip = trace->skip;

	low = (unsigned long)task_stack_page(tsk);
	high = low + THREAD_SIZE;
	if (tsk == current)
		fp = (unsigned long)__builtin_frame_address(0);
	else
		fp = tsk->thread.cpu_context.r7;

	while (fp >= low && fp <= (high - 8) && !(fp & 3)) {
		frame = (struct stackframe *)fp;

		if (tsk != current && in_sched_functions(frame->lr)) {
			;
		} else if (skip) {
			skip--;
		} else {
			trace->entries[trace->nr_entries++] = frame->lr;
			if (trace->nr_entries >= trace->max_entries)
				break;
		}

		/*
		 * The next frame must be at a higher address than the
		 * current frame.
		 */
		low = fp + 8;
		fp = frame->fp;
	}
}
EXPORT_SYMBOL_GPL(save_stack_trace_tsk);

void save_stack_trace(struct stack_trace *trace)
{
	save_stack_trace_tsk(current, trace);
}
EXPORT_SYMBOL_GPL(save_stack_trace);
