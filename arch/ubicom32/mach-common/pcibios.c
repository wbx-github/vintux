// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/mach-common/pcibios.c
 *	PCI interface common management.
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
 *   arch/arm
 */

#include <linux/kernel.h>
#include <linux/pci.h>

/*
 * pcibios_fixup_bus()
 *	Called after each bus is probed, but before its children are examined.
 *
 * Enable SERR, parity checking and, if all devices support it, fast back to back
 * transfers.
 */
void pcibios_fixup_bus(struct pci_bus *bus)
{
	u16 features = PCI_COMMAND_SERR | PCI_COMMAND_PARITY |
		       PCI_COMMAND_FAST_BACK;
	struct pci_dev *dev;
	u16 val;

	list_for_each_entry(dev, &bus->devices, bus_list) {
		pci_read_config_word(dev, PCI_STATUS, &val);
		if (!(val & PCI_STATUS_FAST_BACK))
			features &= ~PCI_COMMAND_FAST_BACK;

		if ((dev->class >> 8) == PCI_CLASS_BRIDGE_PCI) {
			pci_read_config_word(dev, PCI_BRIDGE_CONTROL, &val);
			val |= PCI_BRIDGE_CTL_PARITY |
			       PCI_BRIDGE_CTL_MASTER_ABORT;
			val &= ~(PCI_BRIDGE_CTL_BUS_RESET |
				 PCI_BRIDGE_CTL_FAST_BACK);
			pci_write_config_word(dev, PCI_BRIDGE_CONTROL, val);
		}
	}

	list_for_each_entry(dev, &bus->devices, bus_list) {
		pci_read_config_word(dev, PCI_COMMAND, &val);
		pci_write_config_word(dev, PCI_COMMAND, val | features);
		pci_write_config_byte(dev, PCI_CACHE_LINE_SIZE,
				      L1_CACHE_BYTES >> 2);
	}

	/* Propagate the flags to the PCI bridge. */
	if (bus->self && pci_is_bridge(bus->self)) {
		if (features & PCI_COMMAND_FAST_BACK)
			bus->bridge_ctl |= PCI_BRIDGE_CTL_FAST_BACK;
		if (features & PCI_COMMAND_PARITY)
			bus->bridge_ctl |= PCI_BRIDGE_CTL_PARITY;
	}
}
