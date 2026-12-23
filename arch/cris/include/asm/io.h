/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_CRIS_IO_H
#define _ASM_CRIS_IO_H

#include <asm/page.h>   /* for __va, __pa */
#include <asm/pgtable.h>
#ifdef CONFIG_ETRAX_ARCH_V10
#include <arch/io.h>
#endif

/*
 * Bit 31 of a physical address selects the uncached alias, for page table
 * entries as well (_PAGE_NO_CACHE).  Device memory is always uncached.
 */
#define _PAGE_IOREMAP	(_PAGE_PRESENT | __READABLE | __WRITEABLE | \
			 _PAGE_GLOBAL | _PAGE_KERNEL | _PAGE_NO_CACHE)

#include <asm-generic/io.h>

#endif
