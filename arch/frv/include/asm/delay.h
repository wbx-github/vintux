/* SPDX-License-Identifier: GPL-2.0-or-later */
/* delay.h: FRV delay code
 *
 * Copyright (C) 2003 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */
#ifndef _ASM_DELAY_H
#define _ASM_DELAY_H

#include <linux/math.h>

/*
 * delay loop - runs at __core_clock_speed_HZ / 2 [there are 2 insns in the loop]
 * - __delay_loops_MHz = __core_clock_speed_HZ / 2000000
 */
extern unsigned long __delay_loops_MHz;

static inline void __delay(unsigned long loops)
{
	asm volatile("1:	subicc	%0,#1,%0,icc0	\n"
		     "		bnc	icc0,#2,1b	\n"
		     : "=r" (loops)
		     : "0" (loops)
		     : "icc0"
		     );
}

static inline void udelay(unsigned long usecs)
{
	__delay(usecs * __delay_loops_MHz);
}

static inline void ndelay(unsigned long nsecs)
{
	udelay(DIV_ROUND_UP(nsecs, 1000));
}

#define udelay udelay
#define ndelay ndelay

#endif /* _ASM_DELAY_H */
