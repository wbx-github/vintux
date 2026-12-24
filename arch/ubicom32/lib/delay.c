// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/lib/delay.c
 *   Ubicom32 implementation of udelay()
 *
 * (C) Copyright 2009, Ubicom, Inc.
 *
 * This file is part of the Ubicom32 Linux Kernel Port.
 *
 * The Ubicom32 Linux Kernel Port is free software: you can redistribute
 * it and/or modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, either version 2 of the
 * License, or (at your option) any later version.
 *
 * The Ubicom32 Linux Kernel Port is distributed in the hope that it
 * will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See
 * the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with the Ubicom32 Linux Kernel Port.  If not,
 * see <http://www.gnu.org/licenses/>.
 *
 * Ubicom32 implementation derived from (with many thanks):
 *   arch/m68knommu
 *   arch/blackfin
 *   arch/parisc
 */

#include <linux/delay.h>
#include <linux/export.h>
#include <linux/kernel.h>

#include <asm/ubicom32.h>

/*
 * udelay()
 *	Wait at least the given time, the mptval counter runs with
 *	GEN_CLK_MPT_FREQ.
 */
void udelay(unsigned long usecs)
{
	u32 start = UBICOM32_IO_TIMER->mptval;
	u32 ticks = usecs * (GEN_CLK_MPT_FREQ / 1000000) + 1;

	while (UBICOM32_IO_TIMER->mptval - start < ticks)
		cpu_relax();
}
EXPORT_SYMBOL(udelay);
