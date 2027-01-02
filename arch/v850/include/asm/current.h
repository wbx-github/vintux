/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_CURRENT_H
#define _ASM_V850_CURRENT_H

#ifndef __ASSEMBLER__

struct task_struct;

/* Kept in r16 in the kernel, which is compiled with -ffixed-r16. */
register struct task_struct *current __asm__("r16");
#define get_current()	current

#endif /* !__ASSEMBLER__ */

#endif /* _ASM_V850_CURRENT_H */
