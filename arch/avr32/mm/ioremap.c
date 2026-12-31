// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2004-2006 Atmel Corporation
 */
#include <linux/export.h>
#include <linux/io.h>
#include <linux/mm.h>

#include <asm/addrspace.h>
#include <asm/pgtable.h>

/*
 * Re-map an arbitrary physical address space into the kernel virtual
 * address space. Needed when the kernel wants to access physical
 * memory directly.
 */
void __iomem *ioremap_prot(phys_addr_t phys_addr, size_t size, pgprot_t prot)
{
	phys_addr_t last_addr = phys_addr + size - 1;

	/* Don't allow wraparound or zero size */
	if (!size || last_addr < phys_addr)
		return NULL;

	if (!(pgprot_val(prot) & _PAGE_FLAGS_CACHE_MASK)) {
		/*
		 * Check if we can simply use the P4 segment. This area is
		 * uncacheable, so if caching/buffering is requested, we can't
		 * use it.
		 */
		if (phys_addr >= P4SEG)
			return (void __iomem *)phys_addr;

		/* the same for the P2 segment */
		if (last_addr < HIGHMEM_START)
			return (void __iomem *)P2SEGADDR(phys_addr);
	}

	return generic_ioremap_prot(phys_addr, size, prot);
}
EXPORT_SYMBOL(ioremap_prot);

void iounmap(volatile void __iomem *addr)
{
	/* P2 and P4 are not mapped */
	if (PXSEG((unsigned long)addr) != P3SEG)
		return;

	generic_iounmap(addr);
}
EXPORT_SYMBOL(iounmap);
