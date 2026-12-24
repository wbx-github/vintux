/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_LM32_CURRENT_H
#define _ASM_LM32_CURRENT_H

#ifndef __ASSEMBLER__

struct task_struct;

/* set by __switch_to() */
extern struct task_struct *__current_task;

#define current __current_task

#endif /* __ASSEMBLER__ */

#endif /* _ASM_LM32_CURRENT_H */
