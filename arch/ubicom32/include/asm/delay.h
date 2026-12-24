/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_DELAY_H
#define _ASM_UBICOM32_DELAY_H

static inline void __delay(unsigned long loops)
{
	if (loops == 0)
		return;

	asm volatile (
	"1:	add.4	%0, #-1, %0		\n\t"
	"	jmpne.f	1b			\n\t"
		: "+d" (loops)
		:
		: "cc"
	);
}

extern void udelay(unsigned long usecs);

#include <linux/math.h>
#define ndelay(n)	udelay(DIV_ROUND_UP(n, 1000))

#endif /* _ASM_UBICOM32_DELAY_H */
