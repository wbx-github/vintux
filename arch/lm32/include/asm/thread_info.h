/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_LM32_THREAD_INFO_H
#define _ASM_LM32_THREAD_INFO_H

#include <asm/page.h>

#define THREAD_SIZE_ORDER	1
#define THREAD_SIZE		(PAGE_SIZE << THREAD_SIZE_ORDER)

#ifndef __ASSEMBLER__

/* the first member of task_struct (THREAD_INFO_IN_TASK) */
struct thread_info {
	unsigned long		flags;		/* TIF_... */
	unsigned long		syscall_work;	/* SYSCALL_WORK_... */
	int			preempt_count;	/* 0 => preemptable, <0 => BUG */
};

#define INIT_THREAD_INFO(tsk)			\
{						\
	.flags		= 0,			\
	.preempt_count	= INIT_PREEMPT_COUNT,	\
}

#endif /* __ASSEMBLER__ */

#include <asm-generic/thread_info_tif.h>

#endif /* _ASM_LM32_THREAD_INFO_H */
