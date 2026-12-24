/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_THREAD_INFO_H
#define _ASM_UBICOM32_THREAD_INFO_H

#include <asm/page.h>

/* One page of 16 KB holds the thread_info and the kernel stack. */
#define THREAD_SIZE_ORDER	0
#define THREAD_SIZE		(PAGE_SIZE << THREAD_SIZE_ORDER)
#define THREAD_SHIFT		(PAGE_SHIFT + THREAD_SIZE_ORDER)
#define STACK_WARN		(THREAD_SIZE / 8)

#ifndef __ASSEMBLY__

/*
 * The PIC thread finds this structure at sw_ksp[].  The members up to
 * interrupt_nesting are known to assembly code.
 */
struct thread_info {
	struct task_struct	*task;
	unsigned long		flags;
	int			preempt_count;
	int			cpu;
	int			interrupt_nesting;
	unsigned int		irq;
};

#define INIT_THREAD_INFO(tsk)				\
{							\
	.task		= &tsk,				\
	.flags		= 0,				\
	.cpu		= 0,				\
	.preempt_count	= INIT_PREEMPT_COUNT,		\
}

register unsigned long current_stack_pointer asm("sp") __used;

static inline struct thread_info *current_thread_info(void)
{
	return (struct thread_info *)(current_stack_pointer & ~(THREAD_SIZE - 1));
}

#endif /* __ASSEMBLY__ */

#define TIF_SYSCALL_TRACE	0
#define TIF_SIGPENDING		1
#define TIF_NEED_RESCHED	2
#define TIF_NOTIFY_RESUME	3
#define TIF_NOTIFY_SIGNAL	4
#define TIF_MEMDIE		6
#define TIF_RESTORE_SIGMASK	7

#define _TIF_SYSCALL_TRACE	(1 << TIF_SYSCALL_TRACE)
#define _TIF_SIGPENDING		(1 << TIF_SIGPENDING)
#define _TIF_NEED_RESCHED	(1 << TIF_NEED_RESCHED)
#define _TIF_NOTIFY_RESUME	(1 << TIF_NOTIFY_RESUME)
#define _TIF_NOTIFY_SIGNAL	(1 << TIF_NOTIFY_SIGNAL)

/* work to do before a return to user mode */
#define _TIF_WORK_MASK		(_TIF_SIGPENDING | _TIF_NEED_RESCHED | \
				 _TIF_NOTIFY_RESUME | _TIF_NOTIFY_SIGNAL)

#endif /* _ASM_UBICOM32_THREAD_INFO_H */
