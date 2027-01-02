// SPDX-License-Identifier: GPL-2.0
/*
 * Delays and the setup of the machine-dependent timers
 */

#include <linux/delay.h>
#include <linux/export.h>
#include <linux/init.h>
#include <linux/jiffies.h>
#include <linux/math64.h>

#include <asm/machdep.h>

void __delay(unsigned long loops)
{
	if (loops)
		__asm__ __volatile__("1: add -1, %0; bnz 1b"
				     : "+r" (loops) : : "cc");
}
EXPORT_SYMBOL(__delay);

void __udelay(unsigned long usecs)
{
	unsigned long start = mach_clock_usecs();

	/* the first one could be a partial one */
	while (mach_clock_usecs() - start <= usecs)
		cpu_relax();
}
EXPORT_SYMBOL(__udelay);

void __ndelay(unsigned long nsecs)
{
	__udelay(DIV_ROUND_UP(nsecs, 1000));
}
EXPORT_SYMBOL(__ndelay);

/* xloops is in units of 1 / 2^32 seconds */
void __const_udelay(unsigned long xloops)
{
	__udelay(mul_u32_u32(xloops, 1000000) >> 32);
}
EXPORT_SYMBOL(__const_udelay);

/* The timer is too slow to wait for it, use the clock. */
unsigned long calibrate_delay_is_known(void)
{
	const unsigned long loops = 1 << 20;
	unsigned long start, usecs;

	start = mach_clock_usecs();
	__delay(loops);
	usecs = mach_clock_usecs() - start;

	return div_u64((u64)loops * (1000000 / HZ), max(usecs, 1UL));
}

void __init time_init(void)
{
	mach_time_init();
}
