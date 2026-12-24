/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_MMU_CONTEXT_H
#define _ASM_UBICOM32_MMU_CONTEXT_H

#include <linux/sched.h>
#include <linux/mm_types.h>
#include <asm-generic/mm_hooks.h>

extern int init_new_context(struct task_struct *tsk, struct mm_struct *mm);
#define init_new_context init_new_context

extern void context_assign(struct mm_struct *mm);
extern void context_assign_kernel(void);

static inline void switch_mm(struct mm_struct *prev, struct mm_struct *next,
			     struct task_struct *tsk)
{
	context_assign(next);
}

#define enter_lazy_tlb enter_lazy_tlb
static inline void enter_lazy_tlb(struct mm_struct *mm, struct task_struct *tsk)
{
	context_assign_kernel();
}

#include <asm-generic/mmu_context.h>

#endif /* _ASM_UBICOM32_MMU_CONTEXT_H */
