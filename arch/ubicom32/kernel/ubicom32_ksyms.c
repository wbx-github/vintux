// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/kernel/ubicom32_ksyms.c
 *   Ubicom32 architecture compiler support and misc symbols.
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
#include <linux/export.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <net/checksum.h>

EXPORT_SYMBOL(ip_fast_csum);
EXPORT_SYMBOL(csum_partial);
EXPORT_SYMBOL(ip_compute_csum);
EXPORT_SYMBOL(memcpy);
EXPORT_SYMBOL(memset);
EXPORT_SYMBOL(memmove);
EXPORT_SYMBOL(__copy_user);
EXPORT_SYMBOL(__clear_user);

/* functions that the compiler calls */
#define EXPORT_LIBGCC(name)	\
	extern void name(void);	\
	EXPORT_SYMBOL(name)

EXPORT_LIBGCC(__ashldi3);
EXPORT_LIBGCC(__ashrdi3);
EXPORT_LIBGCC(__divsi3);
EXPORT_LIBGCC(__lshrdi3);
EXPORT_LIBGCC(__modsi3);
EXPORT_LIBGCC(__muldi3);
EXPORT_LIBGCC(__udivsi3);
EXPORT_LIBGCC(__umodsi3);
