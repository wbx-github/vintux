// SPDX-License-Identifier: GPL-2.0-only
/*
 *  Copyright (C) 2004-2006 Atmel Corporation
 */

#include <linux/export.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/memblock.h>
#include <linux/mm.h>

#include <asm/mmu_context.h>
#include <asm/page.h>
#include <asm/sections.h>
#include <asm/sysreg.h>
#include <asm/tlb.h>

pgd_t swapper_pg_dir[PTRS_PER_PGD] __page_aligned_bss;

struct page *empty_zero_page;
EXPORT_SYMBOL(empty_zero_page);

/*
 * Cache of MMU context last used.
 */
unsigned long mmu_context_cache = NO_CONTEXT;

/*
 * paging_init() sets up the page tables
 *
 * This routine also unmaps the page at virtual kernel address 0, so
 * that we can trap those pesky NULL-reference errors in the kernel.
 */
void __init paging_init(void)
{
	extern unsigned long _evba;
	unsigned long max_zone_pfn[MAX_NR_ZONES] = { 0 };
	void *zero_page;

	/*
	 * Make sure we can handle exceptions before enabling
	 * paging. Not that we should ever _get_ any exceptions this
	 * early, but you never know...
	 */
	pr_info("Exception vectors start at %px\n", &_evba);
	sysreg_write(EVBA, (unsigned long)&_evba);

	/*
	 * Since we are ready to handle exceptions now, we should let
	 * the CPU generate them...
	 */
	asm volatile("csrf %0" : : "i"(SR_EM_BIT));

	zero_page = memblock_alloc_or_panic(PAGE_SIZE, PAGE_SIZE);

	sysreg_write(PTBR, (unsigned long)swapper_pg_dir);
	enable_mmu();
	pr_info("CPU: Paging enabled\n");

	/* everything is directly mapped and usable for DMA */
	max_zone_pfn[ZONE_NORMAL] = max_low_pfn;
	free_area_init(max_zone_pfn);

	empty_zero_page = virt_to_page(zero_page);
}

static const pgprot_t protection_map[16] = {
	[VM_NONE]					= __P000,
	[VM_READ]					= __P001,
	[VM_WRITE]					= __P010,
	[VM_WRITE | VM_READ]				= __P011,
	[VM_EXEC]					= __P100,
	[VM_EXEC | VM_READ]				= __P101,
	[VM_EXEC | VM_WRITE]				= __P110,
	[VM_EXEC | VM_WRITE | VM_READ]			= __P111,
	[VM_SHARED]					= __S000,
	[VM_SHARED | VM_READ]				= __S001,
	[VM_SHARED | VM_WRITE]				= __S010,
	[VM_SHARED | VM_WRITE | VM_READ]		= __S011,
	[VM_SHARED | VM_EXEC]				= __S100,
	[VM_SHARED | VM_EXEC | VM_READ]			= __S101,
	[VM_SHARED | VM_EXEC | VM_WRITE]		= __S110,
	[VM_SHARED | VM_EXEC | VM_WRITE | VM_READ]	= __S111
};
DECLARE_VM_GET_PAGE_PROT
