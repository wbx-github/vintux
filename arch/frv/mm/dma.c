// SPDX-License-Identifier: GPL-2.0-or-later
/* dma.c: keep the caches coherent with DMA
 *
 * Copyright (C) 2004 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 *
 * Coherent memory comes from the region that setup_arch() has set aside, see
 * CONFIG_RESERVE_DMA_COHERENT.
 */

#include <linux/dma-map-ops.h>
#include <asm/cacheflush.h>

void arch_sync_dma_for_device(phys_addr_t paddr, size_t size,
			      enum dma_data_direction dir)
{
	/* what is dirty must not get written back over what the device stores */
	frv_cache_wback_inv(paddr, paddr + size);
}

void arch_sync_dma_for_cpu(phys_addr_t paddr, size_t size,
			   enum dma_data_direction dir)
{
	/*
	 * the lines have been clean since the call above, so writing back
	 * does no harm to neighbouring data in the first and last one
	 */
	if (dir != DMA_TO_DEVICE)
		frv_cache_wback_inv(paddr, paddr + size);
}
