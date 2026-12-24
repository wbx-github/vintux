// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/mach-common/pcie_msi.c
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

#include <linux/irq.h>
#include <linux/kernel.h>
#include <linux/msi.h>
#include <linux/pci.h>

#include "pcie.h"

static void ubi32_msi_nop(struct irq_data *d)
{
}

/* The status bit was cleared by the interrupt handler of the port. */
static struct irq_chip ubi32_pcie_msi_chip = {
	.name		= "PCIE-MSI",
	.irq_ack	= ubi32_msi_nop,
	.irq_enable	= pci_msi_unmask_irq,
	.irq_disable	= pci_msi_mask_irq,
	.irq_mask	= pci_msi_mask_irq,
	.irq_unmask	= pci_msi_unmask_irq,
};

void arch_teardown_msi_irq(unsigned int irq)
{
	struct pcie_port *pp = irq_get_chip_data(irq);
	unsigned long flags;

	irq_set_chip_and_handler(irq, NULL, NULL);
	irq_set_chip_data(irq, NULL);

	spin_lock_irqsave(&pp->conf_lock, flags);
	pp->msi_irq_in_use &= ~(1 << (irq - pp->msi_irq_base));
	spin_unlock_irqrestore(&pp->conf_lock, flags);
}

int arch_setup_msi_irq(struct pci_dev *pdev, struct msi_desc *desc)
{
	struct pcie_port *pp = pdev->bus->sysdata;
	struct msi_msg msg = { };
	unsigned long flags;
	int irq, pos;

	spin_lock_irqsave(&pp->conf_lock, flags);
	pos = ffz(pp->msi_irq_in_use);
	if (pos < PCIE_PORT_MSI_MAX)
		pp->msi_irq_in_use |= 1 << pos;
	spin_unlock_irqrestore(&pp->conf_lock, flags);

	if (pos >= PCIE_PORT_MSI_MAX)
		return -ENOSPC;

	irq = pp->msi_irq_base + pos;
	irq_set_chip_data(irq, pp);
	irq_set_msi_desc(irq, desc);

	/* a write to this address sets bit pos of imsistatus */
	msg.address_lo = pp->msi_addr;
	msg.data = pos;
	pci_write_msi_msg(irq, &msg);

	irq_set_chip_and_handler(irq, &ubi32_pcie_msi_chip, handle_simple_irq);
	return 0;
}
