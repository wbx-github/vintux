// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/kernel/dma.c
 *   Ubicom32 architecture dynamic DMA mapping support.
 *
 * (C) Copyright 2009, Ubicom, Inc.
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
 *   arch/mips
 */

#include <linux/dma-direct.h>
#include <linux/dma-map-ops.h>
#include <linux/mm.h>

#include <asm/cacheflush.h>

/*
 * The data cache does not snoop.  There is no way to invalidate lines without
 * writing them back that is known to work, so write back and invalidate before
 * the device gets the buffer.  Nothing has to be done after a transfer, the CPU
 * does not read ahead.
 */
void arch_sync_dma_for_device(phys_addr_t paddr, size_t size,
			      enum dma_data_direction dir)
{
	flush_dcache_range((unsigned long)paddr, (unsigned long)paddr + size);
}

/* Coherent memory is remapped with PTE_NONCACHED, see pgprot_noncached(). */
void arch_dma_prep_coherent(struct page *page, size_t size)
{
	unsigned long addr = (unsigned long)page_address(page);

	flush_dcache_range(addr, addr + PAGE_ALIGN(size));
}
