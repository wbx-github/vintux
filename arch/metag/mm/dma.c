// SPDX-License-Identifier: GPL-2.0
/*
 * Cache maintenance for DMA.
 *
 * Copyright (C) 2005-2013 Imagination Technologies Ltd.
 */

#include <linux/dma-map-ops.h>
#include <linux/mm.h>

#include <asm/cacheflush.h>
#include <asm/l2cache.h>

/*
 * make an area consistent to devices.
 */
void arch_sync_dma_for_device(phys_addr_t paddr, size_t size,
			      enum dma_data_direction dir)
{
	void *vaddr = phys_to_virt(paddr);

	/*
	 * Ensure any writes get through the write combiner. This is necessary
	 * even with DMA_FROM_DEVICE, or the write may dirty the cache after
	 * we've invalidated it and get written back during the DMA.
	 */

	barrier();

	switch (dir) {
	case DMA_BIDIRECTIONAL:
		/*
		 * Writeback to ensure the device can see our latest changes and
		 * so that we have no dirty lines, and invalidate the cache
		 * lines too in preparation for receiving the buffer back
		 * (arch_sync_dma_for_cpu) later.
		 */
		flush_dcache_region(vaddr, size);
		break;
	case DMA_TO_DEVICE:
		/*
		 * Writeback to ensure the device can see our latest changes.
		 * There's no need to invalidate as the device shouldn't write
		 * to the buffer.
		 */
		writeback_dcache_region(vaddr, size);
		break;
	case DMA_FROM_DEVICE:
		/*
		 * Invalidate to ensure we have no dirty lines that could get
		 * written back during the DMA. It's also safe to flush
		 * (writeback) here if necessary.
		 */
		invalidate_dcache_region(vaddr, size);
		break;
	default:
		BUG();
	}

	wmb();
}

/*
 * make an area consistent to the core.
 */
void arch_sync_dma_for_cpu(phys_addr_t paddr, size_t size,
			   enum dma_data_direction dir)
{
	/*
	 * Hardware L2 cache prefetch doesn't occur across 4K physical
	 * boundaries, however according to Documentation/core-api/dma-api-howto.rst
	 * kmalloc'd memory is DMA'able, so accesses in nearby memory could
	 * trigger a cache fill in the DMA buffer.
	 *
	 * This should never cause dirty lines, so a flush or invalidate should
	 * be safe to allow us to see data from the device.
	 */
	if (_meta_l2c_pf_is_enabled() && dir != DMA_TO_DEVICE)
		invalidate_dcache_region(phys_to_virt(paddr), size);

	rmb();
}

/*
 * Get rid of any data that might be lurking in the cache for the kernel
 * direct-mapped region before the memory gets mapped uncached.
 */
void arch_dma_prep_coherent(struct page *page, size_t size)
{
	flush_dcache_region(page_address(page), size);
}
