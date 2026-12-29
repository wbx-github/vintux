/* SPDX-License-Identifier: GPL-2.0-or-later */
/* bug.h: FRV bug trapping
 *
 * Copyright (C) 2003 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */
#ifndef _ASM_BUG_H
#define _ASM_BUG_H

#include <linux/linkage.h>

#if defined(CONFIG_BUG) && defined(CONFIG_GDBSTUB) && !defined(__ASSEMBLER__)
/*
 * Tell the user there is some problem, and let the debugger have a look at it
 */
extern asmlinkage void __debug_bug_trap(int signr);
extern void __debug_bug_printk(const char *file, unsigned int line);

#define HAVE_ARCH_BUG
#define BUG()					\
do {						\
	__debug_bug_printk(__FILE__, __LINE__);	\
	do {					\
		__debug_bug_trap(6 /*SIGABRT*/);	\
		asm volatile("nop");		\
	} while (1);				\
} while (0)

#endif

#include <asm-generic/bug.h>

#ifndef __ASSEMBLER__
extern __printf(1, 2) void die_if_kernel(const char *, ...);
#endif

#endif /* _ASM_BUG_H */
