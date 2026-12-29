/* SPDX-License-Identifier: GPL-2.0-or-later */
/* pci.h: FR-V specific PCI declarations
 *
 * Copyright (C) 2003 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 * - Derived from include/asm-m68k/pci.h
 */

#ifndef _ASM_FRV_PCI_H
#define _ASM_FRV_PCI_H

#include <asm/mb-regs.h>

#define pcibios_assign_all_busses()	0

/* Return the index of the PCI controller for device PDEV. */
#define pci_controller_num(PDEV)	(0)

/*
 * These are pretty much arbitrary with the CoMEM implementation.
 * We have the whole address space to ourselves.
 */
#define PCIBIOS_MIN_IO		0x100
#define PCIBIOS_MIN_MEM		0x00010000

#include <asm-generic/pci.h>

#endif /* _ASM_FRV_PCI_H */
