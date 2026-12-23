// SPDX-License-Identifier: GPL-2.0
/*
 *  linux/arch/cris/mm/init.c
 *
 *  Copyright (C) 1995  Linus Torvalds
 *  Copyright (C) 2000,2001  Axis Communications AB
 *
 *  Authors:  Bjorn Wesen (bjornw@axis.com)
 *
 */

#include <linux/init.h>
#include <linux/export.h>
#include <linux/memblock.h>
#include <linux/mm.h>

#include <asm/page.h>
#include <asm/pgtable.h>

unsigned long empty_zero_page;
EXPORT_SYMBOL(empty_zero_page);

/* Called at the end of paging_init(). */
void __init cris_zones_init(void)
{
	unsigned long max_zone_pfn[MAX_NR_ZONES] = { 0 };

	empty_zero_page = (unsigned long)memblock_alloc_or_panic(PAGE_SIZE,
								 PAGE_SIZE);

	/* All of the memory is directly mapped and usable for DMA. */
	max_zone_pfn[ZONE_NORMAL] = max_low_pfn;
	free_area_init(max_zone_pfn);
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
