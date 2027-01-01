#include <linux/export.h>
#include <linux/ftrace.h>
#include <linux/sched.h>
#include <linux/sched/debug.h>
#include <linux/sched/task_stack.h>
#include <linux/ptrace.h>
#include <linux/stacktrace.h>

#include <asm/stacktrace.h>

#if defined(CONFIG_FRAME_POINTER)

extern char __TBIBoingVec[], __TBIResume[];

/*
 * Unwind the current stack frame and store the new register values in the
 * structure passed as argument. Unwinding is equivalent to a function return,
 * hence the new PC value rather than LR should be used for backtrace.
 */
int notrace unwind_frame(struct stackframe *frame)
{
	struct metag_frame *fp = (struct metag_frame *)frame->fp;
	unsigned long lr;
	unsigned long fpnew;

	if (frame->fp & 0x7)
		return -EINVAL;

	fpnew = fp->fp;
	lr = fp->lr - 4;

	/* If we've reached TBIBoingVec then we're at an interrupt
	 * entry point or a syscall entry point. The frame pointer
	 * points to a pt_regs which can be used to continue tracing on
	 * the other side of the boing.
	 */
	if (lr >= (unsigned long)__TBIBoingVec &&
	    lr < (unsigned long)__TBIResume) {
		struct pt_regs *regs = (struct pt_regs *)fpnew;
		if (user_mode(regs))
			return -EINVAL;
		fpnew = regs->ctx.AX[1].U0;
		lr = regs->ctx.DX[4].U1;
	}

	/* stack grows up, so frame pointers must decrease */
	if (fpnew < (ALIGN_DOWN((unsigned long)fp, THREAD_SIZE) +
		     sizeof(struct thread_info)) || fpnew >= (unsigned long)fp)
		return -EINVAL;

	/* restore the registers from the stack frame */
	frame->fp = fpnew;
	frame->pc = lr;

	return 0;
}
#else
int notrace unwind_frame(struct stackframe *frame)
{
	struct metag_frame *sp = (struct metag_frame *)frame->sp;

	if (frame->sp & 0x7)
		return -EINVAL;

	while (!kstack_start(sp)) {
		unsigned long addr = sp->lr - 4;
		sp--;

		if (__kernel_text_address(addr)) {
			frame->sp = (unsigned long)sp;
			frame->pc = addr;
			return 0;
		}
	}
	return -EINVAL;
}
#endif

void notrace walk_stackframe(struct stackframe *frame,
		     int (*fn)(struct stackframe *, void *), void *data)
{
	while (1) {
		int ret;

		if (fn(frame, data))
			break;
		ret = unwind_frame(frame);
		if (ret < 0)
			break;
	}
}
EXPORT_SYMBOL(walk_stackframe);

struct return_address_data {
	unsigned int level;
	void *addr;
};

static int notrace save_return_addr(struct stackframe *frame, void *d)
{
	struct return_address_data *data = d;

	if (data->level--)
		return 0;

	data->addr = (void *)frame->pc;
	return 1;
}

void * notrace return_address(unsigned int level)
{
	struct return_address_data data = {
		.level = level + 2,	/* this function and its caller */
	};
	struct stackframe frame = {
		.fp = (unsigned long)__builtin_frame_address(0),
		.sp = current_stack_pointer,
		.lr = (unsigned long)__builtin_return_address(0),
		.pc = (unsigned long)return_address,
	};

	walk_stackframe(&frame, save_return_addr, &data);

	return data.addr;
}
EXPORT_SYMBOL_GPL(return_address);

#ifdef CONFIG_STACKTRACE
struct stack_trace_data {
	stack_trace_consume_fn consume_entry;
	void *cookie;
};

static int save_trace(struct stackframe *frame, void *d)
{
	struct stack_trace_data *data = d;

	return !data->consume_entry(data->cookie, frame->pc);
}

void arch_stack_walk(stack_trace_consume_fn consume_entry, void *cookie,
		     struct task_struct *task, struct pt_regs *regs)
{
	struct stack_trace_data data = { consume_entry, cookie };
	struct stackframe frame;

	if (regs) {
		frame.fp = regs->ctx.AX[1].U0;
		frame.sp = regs->ctx.AX[0].U0;
		frame.lr = regs->ctx.DX[4].U1;
		frame.pc = regs->ctx.CurrPC;
	} else if (task != current) {
		/*
		 * What guarantees do we have here that 'task' is not running
		 * on another CPU?  For now, ignore it as we can't guarantee we
		 * won't explode.
		 */
		if (IS_ENABLED(CONFIG_SMP))
			return;

		frame.fp = thread_saved_fp(task);
		frame.sp = thread_saved_sp(task);
		frame.lr = 0;		/* recovered from the stack */
		frame.pc = thread_saved_pc(task);
	} else {
		frame.fp = (unsigned long)__builtin_frame_address(0);
		frame.sp = current_stack_pointer;
		frame.lr = (unsigned long)__builtin_return_address(0);
		frame.pc = (unsigned long)arch_stack_walk;
	}

	walk_stackframe(&frame, save_trace, &data);
}
#endif
