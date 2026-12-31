/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __ASM_AVR32_IO_H
#define __ASM_AVR32_IO_H

#include <linux/types.h>

#include <asm/addrspace.h>
#include <asm/byteorder.h>
#include <asm/page.h>
#include <asm/pgtable.h>

/* virt_to_phys will only work when address is in P1 or P2 */
static inline phys_addr_t virt_to_phys(const volatile void *address)
{
	return PHYSADDR(address);
}
#define virt_to_phys virt_to_phys

static inline void *phys_to_virt(phys_addr_t address)
{
	return (void *)P1SEGADDR(address);
}
#define phys_to_virt phys_to_virt

/*
 * The registers of the on-chip peripherals are big endian like the CPU, they
 * are accessed with __raw_readl() and __raw_writel().  readl() and friends
 * are for little endian devices, as everywhere.
 *
 * Everything that is addressable without the MMU does not need a mapping.
 */
void __iomem *ioremap_prot(phys_addr_t phys_addr, size_t size, pgprot_t prot);
#define ioremap_prot ioremap_prot
void iounmap(volatile void __iomem *addr);

#define ioremap_wc(addr, size)	\
	ioremap_prot((addr), (size), __pgprot(_PAGE_IOREMAP | _PAGE_BUFFER))

#define iounmap iounmap

#include <asm-generic/io.h>

#endif /* __ASM_AVR32_IO_H */
