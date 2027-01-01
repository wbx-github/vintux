// SPDX-License-Identifier: GPL-2.0
/*
 * Re-map IO memory to kernel address space so that we can access it.
 * Needed for memory-mapped I/O devices mapped outside our normal DRAM
 * window (that is, all memory-mapped I/O devices).
 *
 * Copyright (C) 1995,1996 Linus Torvalds
 *
 * Meta port based on CRIS-port by Axis Communications AB
 */

#include <linux/export.h>
#include <linux/io.h>
#include <linux/mm.h>

/* Custom region addresses are accessible and uncached by default. */
static bool is_custom_region(unsigned long addr)
{
	return addr >= LINSYSCUSTOM_BASE &&
	       addr < (LINSYSCUSTOM_BASE + LINSYSCUSTOM_LIMIT);
}

void __iomem *ioremap_prot(phys_addr_t phys_addr, size_t size, pgprot_t prot)
{
	phys_addr_t last_addr = phys_addr + size - 1;

	/* Don't allow wraparound or zero size */
	if (!size || last_addr < phys_addr)
		return NULL;

	if (is_custom_region(phys_addr))
		return (__force void __iomem *) phys_addr;

	return generic_ioremap_prot(phys_addr, size, prot);
}
EXPORT_SYMBOL(ioremap_prot);

void iounmap(volatile void __iomem *addr)
{
	if (is_custom_region((__force unsigned long)addr))
		return;

	generic_iounmap(addr);
}
EXPORT_SYMBOL(iounmap);
