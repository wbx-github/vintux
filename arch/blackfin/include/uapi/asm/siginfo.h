/* SPDX-License-Identifier: GPL-2.0+ WITH Linux-syscall-note */
/*
 * Copyright 2004-2008 Analog Devices Inc.
 *
 * Licensed under the GPL-2 or later.
 */

#ifndef _UAPI_BFIN_SIGINFO_H
#define _UAPI_BFIN_SIGINFO_H

#include <linux/types.h>
#include <asm-generic/siginfo.h>

/*
 * Blackfin specific codes, some of them have the same value as a generic one.
 */
#define ILL_ILLPARAOP	2	/* illegal opcode combine */
#define ILL_ILLEXCPT	4	/* unrecoverable exception */
#define ILL_CPLB_VI	9	/* D/I CPLB protect violation */
#define ILL_CPLB_MISS	10	/* D/I CPLB miss */
#define ILL_CPLB_MULHIT	11	/* D/I CPLB multiple hit */
#define SEGV_STACKFLOW	3	/* stack overflow */
#define BUS_OPFETCH	4	/* error from instruction fetch */
#define TRAP_STEP	1	/* single-step breakpoint */
#define TRAP_TRACEFLOW	2	/* trace buffer overflow */
#define TRAP_WATCHPT	3	/* watchpoint match */
#define TRAP_ILLTRAP	4	/* illegal trap */

#define si_uid16	_sifields._kill._uid

#endif /* _UAPI_BFIN_SIGINFO_H */
