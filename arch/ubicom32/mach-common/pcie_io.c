// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/mach-common/pcie_io.c
 *      PCI Express interface management.
 *
 * (C) Copyright 2010, Ubicom, Inc.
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
 *   arch/arm
 *   arch/mips
 */

#include <linux/export.h>
#include <linux/kernel.h>
#include <linux/pci.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/interrupt.h>
#include <asm/ubicom32.h>
#include <asm/cachectl.h>

#include "pcie.h"


#define USE_PCIE_AHBPCI_WIN0 1
//#define USE_PCIE_BE 1

#define ADDR_ALIGN(addr) ((void *)((u32)addr & ~0x03))
#define ADDR_SHIFT(addr) (((u32)addr & 0x03) << 3)

/*
 * The controller has the capability of read/write byte, word.
 * For bringup, let's just read DW through PCI. Improve later.
 */

/*
 * Helper function to find the corresponding pcie port of a pci memory mapped I/O address
 */
static inline struct pcie_port *addr_to_port(const volatile void __iomem *addr)
{
	PCIE_ASSERT(((pcie_ports[0].mem_mask & (u32)addr) == pcie_ports[0].mem_base) ||
		    ((pcie_ports[1].mem_mask & (u32)addr) == pcie_ports[1].mem_base),
		    "bad PCIe address\n");
	return ((pcie_ports[0].mem_mask & (u32)addr) == pcie_ports[0].mem_base) ?
		&pcie_ports[0] : &pcie_ports[1];
}

/*
 * Internal function to read a 32 bit value from a memory mapped space
 */
static u32 __pcie_win0_readl(struct pcie_port *pp, const volatile void __iomem *pci_addr, u32 *val)
{
	struct ubicom32_io_port *ctl = pp->ctl;
	u32 readback_val;

	/* Where to read the BR register */
	u32 *br_addr = (u32 *)((u32)pp->core + ((u32)pci_addr & 4095));

	PCIE_TRACE("read WIN0: REG[%x]\n", (u32)pci_addr);

	/* 
	 * Set high bits then read the value.
	 *
	 * WARNING: The following code is written to create a workaround for an issue
	 * seen at high frequency.  Sometimes when this register is written, the wrong
	 * value ends up in the register.  We will readback the value written and if
	 * it is incorrect, then we will write it again.  The NOPs are required to
	 * prevent the CPU bypass path from fooling us.  Without the NOPs, the CPU does
	 * not actually perform the device register read.
	 */
	do {
		asm volatile (
			"move.4	%[ctl0], %[pci_addr]	\n\t" 
			"nop				\n\t" 
			"nop				\n\t" 
			"nop				\n\t" 
			"nop				\n\t" 
			"nop				\n\t" 
			"move.4	%[rbv], %[ctl0]		\n\t" 
			: [rbv] "=d" (readback_val) 
			: [ctl0] "m" (ctl->ctl0), [pci_addr] "r" ((u32)pci_addr));
		if (readback_val != (u32)pci_addr) {
			PCIE_TRACE("pcie ctl0 retry: expected %x, got %x\n", 
			       (u32)pci_addr, readback_val);
		}
	} while (readback_val != (u32)pci_addr);

	/* Select window0 */
	pcie_nbr_writel(&ctl->ctl1, PCIE_BR_ACCESS_PCIE_REG);
	PCIE_BR_SWITCH_DELAY;

	*val = pcie_br_readl(pp, br_addr);

	PCIE_TRACE("\tread WIN0 completed: REG[%x] => %x\n", (u32)pci_addr, *val);
	pp->wr_cnt = 0;

	return 0;
}

/*
 * Internal function to write a 32 bit value into a memory mapped space
 */
static u32 __pcie_win0_writel(struct pcie_port *pp, u32 val, const volatile void __iomem *pci_addr)
{
	struct ubicom32_io_port *ctl = pp->ctl;
	u32 readback_val;

	/* Where to read the BR register */
	u32 *br_addr = (u32 *)((u32)pp->core + ((u32)pci_addr & 4095));

	PCIE_TRACE("write WIN0: REG[%x] <= %x\n", (u32)pci_addr, val);

	/*
	 * When doing consecutive write, the HW may enter deadlock.
	 * Perform a read in case of too many write being done consecutively.
	 */
	if (((s32)(UBICOM32_IO_TIMER->mptval - pp->wr_timestamp) < 0) && (pp->wr_cnt > 0)) {
		u32 istatus;

		pcie_nbr_writel(&ctl->ctl1, PCIE_BR_ACCESS_CORE_REG);
		PCIE_BR_SWITCH_DELAY;

		pcie_br_writel(pp, &pp->core->istatus, PCIE_INTR_CFG_END | PCIE_INTR_CFG_ERROR);
		pcie_br_writel(pp, &pp->core->cfg_fbe, 0xF);
		pcie_br_writel(pp, &pp->core->cfg_control, PCIE_REG_RD | 0x01000000);
		do {
			istatus = pcie_br_readl(pp, &pp->core->istatus);
		} while (!(istatus & (PCIE_INTR_CFG_END | PCIE_INTR_CFG_ERROR)));
		PCIE_ASSERT(!(istatus & PCIE_INTR_CFG_ERROR), "write WIN0: read back error: istatus = %x\n", istatus);
		pp->wr_cnt = 0;
	}

	/* 
	 * Set high bits then read the value.
	 *
	 * WARNING: The following code is written to create a workaround for an issue
	 * seen at high frequency.  Sometimes when this register is written, the wrong
	 * value ends up in the register.  We will readback the value written and if
	 * it is incorrect, then we will write it again.  The NOPs are required to
	 * prevent the CPU bypass path from fooling us.  Without the NOPs, the CPU does
	 * not actually perform the device register read.
	 */
	do {
		asm volatile (
			"move.4	%[ctl0], %[pci_addr]	\n\t" 
			"nop				\n\t" 
			"nop				\n\t" 
			"nop				\n\t" 
			"nop				\n\t" 
			"nop				\n\t" 
			"move.4	%[rbv], %[ctl0]		\n\t" 
			: [rbv] "=d" (readback_val) 
			: [ctl0] "m" (ctl->ctl0), [pci_addr] "r" ((u32)pci_addr));
		if (readback_val != (u32)pci_addr) {
			PCIE_TRACE("pcie ctl0 retry: expected %x, got %x\n", 
			       (u32)pci_addr, readback_val);
		}
	} while (readback_val != (u32)pci_addr);

	/* Select window0 */
	pcie_nbr_writel(&ctl->ctl1, PCIE_BR_ACCESS_PCIE_REG);
	PCIE_BR_SWITCH_DELAY;

	pcie_br_writel(pp, br_addr, val);
	asm volatile ("cycles 33");

	PCIE_TRACE("\twrite WIN0 completed\n");
	pp->wr_cnt++;
	pp->wr_timestamp = UBICOM32_IO_TIMER->mptval + 3;

	return 0;
}

/*
 * Public function to read a 32 bit value from a PCI memory address
 */
unsigned int ubi32_pci_read_u32(const volatile void __iomem *addr)
{
	unsigned int val;
	struct pcie_port *pp = addr_to_port(addr);

	spin_lock_irqsave(&pp->conf_lock, pp->flags);
	__pcie_win0_readl(pp, addr, &val);
	spin_unlock_irqrestore(&pp->conf_lock, pp->flags);
	PCIE_TRACE(" -- read32 for addr %p, val=%x\n", addr, val);
	return val;
}
EXPORT_SYMBOL(ubi32_pci_read_u32);

/*
 * Public function to read a 16 bit value from a PCI memory address
 */
unsigned short ubi32_pci_read_u16(const volatile void __iomem *addr)
{
	unsigned int val, shift;
	struct pcie_port *pp = addr_to_port(addr);

	/* Bit shift count, then find the 32bit aligned addr */
	shift = ADDR_SHIFT(addr);

	spin_lock_irqsave(&pp->conf_lock, pp->flags);
	__pcie_win0_readl(pp, ADDR_ALIGN(addr), &val);
	spin_unlock_irqrestore(&pp->conf_lock, pp->flags);

	val = (val >> shift) & 0xffff;
	PCIE_TRACE(" -- read16 for addr %p, val=%x\n", addr, val);
	return val;
}
EXPORT_SYMBOL(ubi32_pci_read_u16);

/*
 * Public function to read a 8 bit value from a PCI memory address
 */
unsigned char ubi32_pci_read_u8(const volatile void __iomem *addr)
{
	unsigned int val, shift;
	struct pcie_port *pp = addr_to_port(addr);

	/* Bit shift count, then find the 32bit aligned addr */
	shift = ADDR_SHIFT(addr);

	spin_lock_irqsave(&pp->conf_lock, pp->flags);
	__pcie_win0_readl(pp, ADDR_ALIGN(addr), &val);
	spin_unlock_irqrestore(&pp->conf_lock, pp->flags);

	val = (val >> shift) & 0xff;
	PCIE_TRACE(" -- read8 for addr %p, val=%x\n", addr, val);
	return val;
}
EXPORT_SYMBOL(ubi32_pci_read_u8);

/*
 * Public function to write a 32 bit value to a PCI memory address
 */
void ubi32_pci_write_u32(unsigned int value, const volatile void __iomem *addr)
{
	struct pcie_port *pp = addr_to_port(addr);

	PCIE_TRACE(" -- write32 for addr %p, val=%x\n", addr, value);
	spin_lock_irqsave(&pp->conf_lock, pp->flags);
	__pcie_win0_writel(pp, value, addr);
	spin_unlock_irqrestore(&pp->conf_lock, pp->flags);
}
EXPORT_SYMBOL(ubi32_pci_write_u32);

/*
 * Public function to write a 16 bit value to a PCI memory address
 */
void ubi32_pci_write_u16(unsigned short value, const volatile void __iomem *addr)
{
	unsigned int shift;
	struct pcie_port *pp = addr_to_port(addr);
	unsigned int val;

	PCIE_TRACE(" -- write16 for addr %p, val=%x\n", addr, value);
	shift = ADDR_SHIFT(addr);

	spin_lock_irqsave(&pp->conf_lock, pp->flags);
	__pcie_win0_readl(pp, ADDR_ALIGN(addr), &val);
	val &= ~(0xffff << shift);
	val |= value << shift;
	__pcie_win0_writel(pp, val, ADDR_ALIGN(addr));
	spin_unlock_irqrestore(&pp->conf_lock, pp->flags);
}
EXPORT_SYMBOL(ubi32_pci_write_u16);

/*
 * Public function to write a 8 bit value to a PCI memory address
 */
void ubi32_pci_write_u8(unsigned char value, const volatile void __iomem *addr)
{
	unsigned int shift;
	struct pcie_port *pp = addr_to_port(addr);
	unsigned int val;

	PCIE_TRACE(" -- write8 for addr %p, val=%x\n", addr, value);
	shift = ADDR_SHIFT(addr);

	spin_lock_irqsave(&pp->conf_lock, pp->flags);
	__pcie_win0_readl(pp, ADDR_ALIGN(addr), &val);
	val &= ~(0xff << shift);
	val |= value << shift;
	__pcie_win0_writel(pp, val, ADDR_ALIGN(addr));
	spin_unlock_irqrestore(&pp->conf_lock, pp->flags);
}
EXPORT_SYMBOL(ubi32_pci_write_u8);

/*
 * Write a 32bit value into a PCI device's config space register
 * Assumes spinlock of this port is held already by the caller.
 */
u32 __pcie_cfg_writel(struct pcie_port *pp, u32 cfg_addr, u32 val)
{
	u32 istatus;
	struct ubicom32_io_port *ctl = pp->ctl;
	struct pcie_core_regs *core = pp->core;

	PCIE_TRACE("write DMA: REG[%x] <= %x\n", cfg_addr, val);
	pcie_nbr_writel(&ctl->ctl1, PCIE_BR_ACCESS_CORE_REG);
	PCIE_BR_SWITCH_DELAY;

	pcie_br_writel(pp, &core->istatus, PCIE_INTR_CFG_END | PCIE_INTR_CFG_ERROR);
	pcie_br_writel(pp, &core->cfg_wr_data, val);	// Configuration data
	pcie_br_writel(pp, &core->cfg_fbe, 0xf);	// DW Alligned
	pcie_br_writel(pp, &core->cfg_control, PCIE_REG_WR | cfg_addr);
	do {
		istatus = pcie_br_readl(pp, &core->istatus);
	} while (!(istatus & (PCIE_INTR_CFG_END | PCIE_INTR_CFG_ERROR)));

	istatus &= PCIE_INTR_CFG_ERROR;
	PCIE_ASSERT(!istatus, "\twrite CFG error: istatus = %x\n", istatus);
	PCIE_TRACE("\twrite DMA completed\n");

	return istatus;
}

/*
 * Read a DW from a PCI config space register
 * Assumes spinlock of this port is held already by the caller.
 */
u32 __pcie_cfg_readl(struct pcie_port *pp, u32 cfg_addr, u32 *val)
{
	u32 istatus;
	struct ubicom32_io_port *ctl = pp->ctl;
	struct pcie_core_regs *core = pp->core;

	PCIE_TRACE("read DMA: REG[%x]\n", cfg_addr);
	pcie_nbr_writel(&ctl->ctl1, PCIE_BR_ACCESS_CORE_REG);
	PCIE_BR_SWITCH_DELAY;

	pcie_br_writel(pp, &core->istatus, PCIE_INTR_CFG_END | PCIE_INTR_CFG_ERROR);
	pcie_br_writel(pp, &core->cfg_fbe, 0xf);	// DW Alligned
	pcie_br_writel(pp, &core->cfg_control, PCIE_REG_RD | cfg_addr);
	do {
		istatus = pcie_br_readl(pp, &core->istatus);
	} while (!(istatus & (PCIE_INTR_CFG_END | PCIE_INTR_CFG_ERROR)));

	istatus &= PCIE_INTR_CFG_ERROR;
	PCIE_ASSERT(!istatus, "read DMA error: istatus = %x\n", istatus);
	if (istatus) {
		*val = 0;
		return istatus;
	}

	*val = pcie_br_readl(pp, &core->cfg_rd_data);

	PCIE_TRACE("\tread DMA completed: REG[%x] => %x\n", cfg_addr, *val);
	return istatus;
}

/*
 * memcpy_fromio(), memcpy_toio() and memset_io() for PCI memory.  Use 32 bit
 * accesses if possible, narrow writes are read-modify-write cycles.
 */
void ubi32_memcpy_fromio(void *to, const volatile void __iomem *from, size_t len)
{
	if (!IS_PCI_ADDRESS(from)) {
		memcpy(to, (const void __force *)from, len);
		return;
	}

	if (!(((unsigned long)from | (unsigned long)to) & 3)) {
		for (; len >= 4; len -= 4, to += 4, from += 4)
			*(u32 *)to = ubi32_pci_read_u32(from);
	} else if (!(((unsigned long)from | (unsigned long)to) & 1)) {
		for (; len >= 2; len -= 2, to += 2, from += 2)
			*(u16 *)to = ubi32_pci_read_u16(from);
	}
	for (; len; len--, to++, from++)
		*(u8 *)to = ubi32_pci_read_u8(from);
}
EXPORT_SYMBOL(ubi32_memcpy_fromio);

void ubi32_memcpy_toio(volatile void __iomem *to, const void *from, size_t len)
{
	if (!IS_PCI_ADDRESS(to)) {
		memcpy((void __force *)to, from, len);
		return;
	}

	if (!(((unsigned long)from | (unsigned long)to) & 3)) {
		for (; len >= 4; len -= 4, to += 4, from += 4)
			ubi32_pci_write_u32(*(const u32 *)from, to);
	} else if (!(((unsigned long)from | (unsigned long)to) & 1)) {
		for (; len >= 2; len -= 2, to += 2, from += 2)
			ubi32_pci_write_u16(*(const u16 *)from, to);
	}
	for (; len; len--, to++, from++)
		ubi32_pci_write_u8(*(const u8 *)from, to);
}
EXPORT_SYMBOL(ubi32_memcpy_toio);

void ubi32_memset_io(volatile void __iomem *addr, int val, size_t len)
{
	if (!IS_PCI_ADDRESS(addr)) {
		memset((void __force *)addr, val, len);
		return;
	}

	for (; len; len--, addr++)
		ubi32_pci_write_u8(val, addr);
}
EXPORT_SYMBOL(ubi32_memset_io);
