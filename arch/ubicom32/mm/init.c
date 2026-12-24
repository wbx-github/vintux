// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/mm/init.c
 *   Ubicom32 architecture virtual memory initialization.
 *
 * (C) Copyright 2009, Ubicom, Inc.
 *  Copyright (C) 1998  D. Jeff Dionne <jeff@lineo.ca>,
 *                      Kenneth Albanowski <kjahds@kjahds.com>,
 *  Copyright (C) 2000  Lineo, Inc.  (www.lineo.com)
 *
 *  Based on:
 *
 *  linux/arch/m68k/mm/init.c
 *
 *  Copyright (C) 1995  Hamish Macdonald
 *
 *  JAN/1999 -- hacked to support ColdFire (gerg@snapgear.com)
 *  DEC/2000 -- linux 2.4 support <davidm@snapgear.com>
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
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/memblock.h>
#include <linux/mm.h>

#include <asm/mmu_context.h>
#include <asm/pgalloc.h>
#include <asm/pgtable.h>
#include <asm/sections.h>
#include <asm/tlb_hw.h>

/* page tables of the vmalloc space, they are never freed */
#define VMALLOC_PTES	((VMALLOC_END - VMALLOC_START) >> PAGE_SHIFT)
static pte_t vmalloc_ptes[VMALLOC_PTES] __aligned(PAGE_SIZE);

pgd_t swapper_pg_dir[PTRS_PER_PGD] __aligned(PAGE_SIZE);

unsigned long empty_zero_page;
EXPORT_SYMBOL(empty_zero_page);

/*
 * User mappings.  The hardware has no dirty bit and a writable PTE does not
 * fault again.  A shared page that is mapped writable by a read fault must
 * therefore count as dirty from the start, or reclaim drops the data written to
 * it later.  Mappings with dirty accounting use the private protections.
 */
#define PROT_P(bits)		__pgprot(L_PTE_PRESENT | L_PTE_USER | (bits))
#define PROT_S(bits)		__pgprot(L_PTE_PRESENT | L_PTE_USER | L_PTE_WRITE | \
				 L_PTE_DIRTY | (bits))

static const pgprot_t protection_map[16] = {
	[VM_NONE]					= PROT_P(0),
	[VM_READ]					= PROT_P(L_PTE_READ),
	[VM_WRITE]					= PROT_P(0),
	[VM_WRITE | VM_READ]				= PROT_P(L_PTE_READ),
	[VM_EXEC]					= PROT_P(L_PTE_EXEC),
	[VM_EXEC | VM_READ]				= PROT_P(L_PTE_EXEC | L_PTE_READ),
	[VM_EXEC | VM_WRITE]				= PROT_P(L_PTE_EXEC),
	[VM_EXEC | VM_WRITE | VM_READ]			= PROT_P(L_PTE_EXEC | L_PTE_READ),
	[VM_SHARED]					= PROT_P(0),
	[VM_SHARED | VM_READ]				= PROT_P(L_PTE_READ),
	[VM_SHARED | VM_WRITE]				= PROT_S(0),
	[VM_SHARED | VM_WRITE | VM_READ]		= PROT_S(L_PTE_READ),
	[VM_SHARED | VM_EXEC]				= PROT_P(L_PTE_EXEC),
	[VM_SHARED | VM_EXEC | VM_READ]			= PROT_P(L_PTE_EXEC | L_PTE_READ),
	[VM_SHARED | VM_EXEC | VM_WRITE]		= PROT_S(L_PTE_EXEC),
	[VM_SHARED | VM_EXEC | VM_WRITE | VM_READ]	= PROT_S(L_PTE_EXEC | L_PTE_READ),
};
DECLARE_VM_GET_PAGE_PROT

/*
 * init_kernel_page_tables()
 *	Start the TLB thread and populate the kernel part of the page directory.
 */
void __init init_kernel_page_tables(void)
{
	unsigned long addr;
	pte_t *ptep = vmalloc_ptes;

	init_mm.pgd = swapper_pg_dir;
	init_mm.context.asid = UBICOM32_ASID_KERNEL;

	for (addr = VMALLOC_START; addr < VMALLOC_END; addr += PGDIR_SIZE) {
		pmd_populate_kernel(&init_mm, tlb_pmd_offset(swapper_pg_dir, addr),
				    ptep);
		ptep += PTRS_PER_PTE;
	}

	tlb_init();
	context_assign_kernel();
}

void __init paging_init(void)
{
	unsigned long max_zone_pfn[MAX_NR_ZONES] = { 0 };

	min_low_pfn = ARCH_PFN_OFFSET;
	max_low_pfn = PFN_DOWN(memblock_end_of_DRAM());
	max_pfn = max_low_pfn;
	high_memory = __va(PFN_PHYS(max_low_pfn));

	max_zone_pfn[ZONE_NORMAL] = max_low_pfn;
	free_area_init(max_zone_pfn);

	empty_zero_page = (unsigned long)memblock_alloc_or_panic(PAGE_SIZE,
								 PAGE_SIZE);
}
