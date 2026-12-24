/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
/*
 * (C) Copyright 2007
 *     Theobroma Systems <www.theobroma-systems.com>
 */
#ifndef _UAPI_ASM_LM32_SIGCONTEXT_H
#define _UAPI_ASM_LM32_SIGCONTEXT_H

/* not asm/ptrace.h: its macros clash with the C library's sys/ptrace.h */
#include <asm/pt_regs.h>

/*
 * Signal context structure - contains all info to do with the state
 * before the signal handler was invoked.  Note: only add new entries
 * to the end of the structure.
 */
struct sigcontext {
	struct user_pt_regs regs;
	unsigned long oldmask;
};

#endif /* _UAPI_ASM_LM32_SIGCONTEXT_H */
