/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
/*
 * (C) Copyright 2007
 *     Theobroma Systems <www.theobroma-systems.com>
 */
#ifndef _UAPI_ASM_LM32_PTRACE_H
#define _UAPI_ASM_LM32_PTRACE_H

#include <asm/pt_regs.h>

#ifndef __ASSEMBLY__

/* Arbitrarily choose the same ptrace numbers as used by the Sparc code. */
#define PTRACE_GETREGS		12
#define PTRACE_SETREGS		13

#define PTRACE_GETFDPIC		31

#define PTRACE_SYSEMU		32
#define PTRACE_SYSEMU_SINGLESTEP 33

#define PTRACE_GETFDPIC_EXEC	0
#define PTRACE_GETFDPIC_INTERP	1

/* for gdb: PTRACE_PEEKUSR takes register numbers 0 ... 31 and these */
#define PT_TEXT_ADDR		50
#define PT_TEXT_END_ADDR	51
#define PT_DATA_ADDR		52

#endif /* !__ASSEMBLY__ */

#endif /* _UAPI_ASM_LM32_PTRACE_H */
