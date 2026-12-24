/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * arch/ubicom32/include/asm/io.h
 *   I/O memory accessor functions for Ubicom32 architecture.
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
 */
#ifndef _ASM_UBICOM32_IO_H
#define _ASM_UBICOM32_IO_H

/*
 * Accesses to the memory of a PCI device go through a window and are byte
 * swapped, see arch/ubicom32/mach-common/pcie_io.c.  Everything else is part of
 * the chip and uses the byte order of the CPU.
 */
#define PCI_DEV_ADDR_BASE	0xBC000000UL
#define PCI_DEV_ADDR_SIZE	(1UL << 25)
#define PCI_DEV_ADDR_MASK	(~(PCI_DEV_ADDR_SIZE - 1))

#define IS_PCI_ADDRESS(x) \
	(((unsigned long)(x) & PCI_DEV_ADDR_MASK) == PCI_DEV_ADDR_BASE)

extern u32 ubi32_pci_read_u32(const volatile void __iomem *addr);
extern u16 ubi32_pci_read_u16(const volatile void __iomem *addr);
extern u8 ubi32_pci_read_u8(const volatile void __iomem *addr);
extern void ubi32_pci_write_u32(u32 val, const volatile void __iomem *addr);
extern void ubi32_pci_write_u16(u16 val, const volatile void __iomem *addr);
extern void ubi32_pci_write_u8(u8 val, const volatile void __iomem *addr);

#define UBICOM32_READ(name, type, pci)					\
static inline type name(const volatile void __iomem *addr)		\
{									\
	if (IS_ENABLED(CONFIG_PCI) && IS_PCI_ADDRESS(addr))		\
		return pci(addr);					\
	return *(const volatile type __force *)addr;			\
}

#define UBICOM32_WRITE(name, type, pci)					\
static inline void name(type val, volatile void __iomem *addr)		\
{									\
	if (IS_ENABLED(CONFIG_PCI) && IS_PCI_ADDRESS(addr))		\
		pci(val, addr);						\
	else								\
		*(volatile type __force *)addr = val;			\
}

#define readb readb
UBICOM32_READ(readb, u8, ubi32_pci_read_u8)
#define readw readw
UBICOM32_READ(readw, u16, ubi32_pci_read_u16)
#define readl readl
UBICOM32_READ(readl, u32, ubi32_pci_read_u32)
#define writeb writeb
UBICOM32_WRITE(writeb, u8, ubi32_pci_write_u8)
#define writew writew
UBICOM32_WRITE(writew, u16, ubi32_pci_write_u16)
#define writel writel
UBICOM32_WRITE(writel, u32, ubi32_pci_write_u32)

#define readb_relaxed(addr)		readb(addr)
#define readw_relaxed(addr)		readw(addr)
#define readl_relaxed(addr)		readl(addr)
#define writeb_relaxed(val, addr)	writeb(val, addr)
#define writew_relaxed(val, addr)	writew(val, addr)
#define writel_relaxed(val, addr)	writel(val, addr)

#ifdef CONFIG_PCI
extern void ubi32_memcpy_fromio(void *to, const volatile void __iomem *from,
				size_t len);
extern void ubi32_memcpy_toio(volatile void __iomem *to, const void *from,
			      size_t len);
extern void ubi32_memset_io(volatile void __iomem *addr, int val, size_t count);
#define memcpy_fromio(to, from, len)	ubi32_memcpy_fromio(to, from, len)
#define memcpy_toio(to, from, len)	ubi32_memcpy_toio(to, from, len)
#define memset_io(addr, val, count)	ubi32_memset_io(addr, val, count)
#endif

/* The I/O space is not mapped by the MMU and not cached. */
#define ioremap ioremap
static inline void __iomem *ioremap(phys_addr_t paddr, size_t size)
{
	return (void __iomem *)(unsigned long)paddr;
}

#define iounmap iounmap
static inline void iounmap(volatile void __iomem *addr)
{
}

#include <asm-generic/io.h>

#endif /* _ASM_UBICOM32_IO_H */
