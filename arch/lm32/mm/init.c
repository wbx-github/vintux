// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * (C) Copyright 2007
 *     Theobroma Systems <www.theobroma-systems.com>
 */

#include <linux/init.h>
#include <linux/memblock.h>
#include <linux/mm.h>

unsigned long empty_zero_page[PAGE_SIZE / sizeof(unsigned long)] __page_aligned_bss;
EXPORT_SYMBOL(empty_zero_page);

void __init paging_init(void);

void __init paging_init(void)
{
	unsigned long max_zone_pfn[MAX_NR_ZONES] = { 0 };

	high_memory = (void *)memory_end;
	max_zone_pfn[ZONE_NORMAL] = max_low_pfn;
	free_area_init(max_zone_pfn);
}
