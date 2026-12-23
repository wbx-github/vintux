// SPDX-License-Identifier: GPL-2.0
#include <linux/export.h>
#include <linux/extable.h>
#include <linux/sched.h>
#include <linux/sched/debug.h>
#include <linux/stacktrace.h>

static bool save_trace(struct stack_trace *trace, unsigned long addr,
		       bool nosched)
{
	if (nosched && in_sched_functions(addr))
		return false;

	if (trace->skip > 0) {
		trace->skip--;
		return false;
	}

	if (trace->nr_entries < trace->max_entries)
		trace->entries[trace->nr_entries++] = addr;

	return trace->nr_entries >= trace->max_entries;
}

/* There is no frame pointer, take everything that looks like a text address. */
void save_stack_trace_tsk(struct task_struct *tsk, struct stack_trace *trace)
{
	unsigned long sp = tsk == current ? rdsp() : tsk->thread.ksp;
	unsigned long high = ALIGN(sp, THREAD_SIZE);

	for (sp = ALIGN(sp, 4); sp + 4 <= high; sp += 4) {
		unsigned long addr = *(unsigned long *)sp;

		if (kernel_text_address(addr) &&
		    save_trace(trace, addr, tsk != current))
			break;
	}
}
EXPORT_SYMBOL_GPL(save_stack_trace_tsk);

void save_stack_trace(struct stack_trace *trace)
{
	save_stack_trace_tsk(current, trace);
}
EXPORT_SYMBOL_GPL(save_stack_trace);
