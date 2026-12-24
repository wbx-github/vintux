/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_PROCESSOR_H
#define _ASM_UBICOM32_PROCESSOR_H

#include <linux/compiler.h>
#include <asm/ptrace.h>
#include <asm/segment.h>
#include <asm/ubicom32.h>

#define CPU			"IP8K"

#define TASK_SIZE		UBICOM32_FDPIC_STACK_END
#define STACK_TOP		TASK_SIZE
#define STACK_TOP_MAX		TASK_SIZE
#define TASK_UNMAPPED_BASE	UBICOM32_FDPIC_MAPPED_START

#ifndef __ASSEMBLY__

struct task_struct;

/* switch_to.S depends on the order */
struct thread_struct {
	unsigned long  d10;
	unsigned long  d11;
	unsigned long  d12;
	unsigned long  d13;
	unsigned long  a1;
	unsigned long  a2;
	unsigned long  a5;	/* return address */
	unsigned long  a6;
	unsigned long  sp;
};

#define INIT_THREAD {							\
	.sp = sizeof(init_stack) + (unsigned long)init_stack - 8,	\
}

extern void start_thread(struct pt_regs *regs, unsigned long pc,
			 unsigned long sp);
extern unsigned long __get_wchan(struct task_struct *p);

/* 8 bytes of padding are at the end of the kernel stack */
#define task_pt_regs(task)						\
	((struct pt_regs *)((unsigned long)(task)->stack + THREAD_SIZE - 8) - 1)

#define KSTK_EIP(tsk)		(task_pt_regs(tsk)->pc)
#define KSTK_ESP(tsk)		(task_pt_regs(tsk)->an[7])

#define cpu_relax()		barrier()

extern void processor_init(void);
extern unsigned int processor_timers(void);
extern unsigned int processor_threads(void);
extern unsigned int processor_frequency(void);
extern unsigned int processor_ddr_frequency(void);
extern int processor_interrupts(unsigned int *int0, unsigned int *int1);
extern void processor_ocm(unsigned long *socm, unsigned long *eocm);
extern void processor_dram(unsigned long *sdram, unsigned long *edram);

#define ARCH_HAS_PREFETCH
static inline void prefetch(const void *ptr)
{
	asm ("prefetch (%0)" : : "a" (ptr));
}

#define ARCH_HAS_PREFETCHW
#define prefetchw(ptr)		prefetch(ptr)

#endif /* __ASSEMBLY__ */

#endif /* _ASM_UBICOM32_PROCESSOR_H */
