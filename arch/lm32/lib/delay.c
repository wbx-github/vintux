// SPDX-License-Identifier: GPL-2.0
#include <linux/delay.h>
#include <linux/export.h>
#include <linux/param.h>

#include <asm/processor.h>

void __delay(unsigned long loops)
{
	asm volatile(
		"1:	be	%0, r0, 2f\n"
		"	addi	%0, %0, -1\n"
		"	bi	1b\n"
		"2:\n"
		: "+r" (loops));
}
EXPORT_SYMBOL(__delay);

/* xloops is the delay in units of 2^-32 seconds */
void __const_udelay(unsigned long xloops)
{
	unsigned long long loops;

	loops = (unsigned long long)xloops * loops_per_jiffy * HZ;
	__delay((loops >> 32) + 1);
}
EXPORT_SYMBOL(__const_udelay);

void __udelay(unsigned long usecs)
{
	__const_udelay(usecs * UDELAY_CONST_MULT);
}
EXPORT_SYMBOL(__udelay);

void __ndelay(unsigned long nsecs)
{
	__const_udelay(nsecs * NDELAY_CONST_MULT);
}
EXPORT_SYMBOL(__ndelay);
