/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_BUG_H
#define _ASM_V850_BUG_H

#include <asm-generic/bug.h>

struct pt_regs;

void __noreturn die(const char *str, struct pt_regs *regs, long err);

#endif /* _ASM_V850_BUG_H */
