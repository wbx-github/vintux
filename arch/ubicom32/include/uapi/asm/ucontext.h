/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef _UAPI_ASM_UBICOM32_UCONTEXT_H
#define _UAPI_ASM_UBICOM32_UCONTEXT_H

struct ucontext {
	struct sigcontext uc_mcontext;
	unsigned long	  uc_flags;
	struct ucontext  *uc_link;
	stack_t		  uc_stack;
	sigset_t	  uc_sigmask;	/* mask last for extensibility */
};

#endif
