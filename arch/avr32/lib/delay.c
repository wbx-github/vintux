// SPDX-License-Identifier: GPL-2.0-only
/*
 *      Precise Delay Loops for avr32
 *
 *      Copyright (C) 1993 Linus Torvalds
 *      Copyright (C) 1997 Martin Mares <mj@atrey.karlin.mff.cuni.cz>
 *	Copyright (C) 2005-2006 Atmel Corporation
 */

#include <linux/delay.h>
#include <linux/export.h>
#include <linux/param.h>
#include <linux/types.h>

#include <asm/sysreg.h>

void __delay(unsigned long loops)
{
	unsigned long bclock = sysreg_read(COUNT);

	while (sysreg_read(COUNT) - bclock < loops)
		;
}
EXPORT_SYMBOL(__delay);

void __const_udelay(unsigned long xloops)
{
	__delay(((u64)(loops_per_jiffy * HZ) * xloops) >> 32);
}
EXPORT_SYMBOL(__const_udelay);

void __udelay(unsigned long usecs)
{
	__const_udelay(usecs * 0x000010c7); /* 2**32 / 1000000 (rounded up) */
}
EXPORT_SYMBOL(__udelay);

void __ndelay(unsigned long nsecs)
{
	__const_udelay(nsecs * 0x00005); /* 2**32 / 1000000000 (rounded up) */
}
EXPORT_SYMBOL(__ndelay);
