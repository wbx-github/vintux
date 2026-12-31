/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __ASM_AVR32_CURRENT_H
#define __ASM_AVR32_CURRENT_H

#ifndef __ASSEMBLER__

#include <linux/thread_info.h>

struct task_struct;

static __always_inline struct task_struct *get_current(void)
{
	return current_thread_info()->task;
}

#define current get_current()

#endif /* __ASSEMBLER__ */
#endif /* __ASM_AVR32_CURRENT_H */
