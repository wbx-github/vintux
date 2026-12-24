/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_SWITCH_TO_H
#define _ASM_UBICOM32_SWITCH_TO_H

struct task_struct;
struct thread_struct;

extern struct task_struct *__switch_to(struct task_struct *prev,
				       struct thread_struct *prev_switch,
				       struct thread_struct *next_switch);

#define switch_to(prev, next, last)					\
do {									\
	(last) = __switch_to(prev, &(prev)->thread, &(next)->thread);	\
} while (0)

#endif /* _ASM_UBICOM32_SWITCH_TO_H */
