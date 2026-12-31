// SPDX-License-Identifier: GPL-2.0-only
/*
 *  Copyright (C) 2004-2006 Atmel Corporation
 */

#include <linux/dma-map-ops.h>
#include <linux/mm.h>

#include <asm/addrspace.h>
#include <asm/cacheflush.h>
#include <asm/io.h>

void arch_sync_dma_for_device(phys_addr_t paddr, size_t size,
			      enum dma_data_direction dir)
{
	void *vaddr = phys_to_virt(paddr);

	switch (dir) {
	case DMA_FROM_DEVICE:		/* invalidate only */
		invalidate_dcache_region(vaddr, size);
		break;
	case DMA_TO_DEVICE:		/* writeback only */
		clean_dcache_region(vaddr, size);
		break;
	case DMA_BIDIRECTIONAL:		/* writeback and invalidate */
		flush_dcache_region(vaddr, size);
		break;
	default:
		BUG();
	}
}

/*
 * When accessing physical memory with valid cache data, we get a cache hit
 * even if the virtual memory region is marked as uncached.
 */
void arch_dma_prep_coherent(struct page *page, size_t size)
{
	flush_dcache_region(page_address(page), size);
}

void *arch_dma_set_uncached(void *addr, size_t size)
{
	return P2SEGADDR(addr);
}
