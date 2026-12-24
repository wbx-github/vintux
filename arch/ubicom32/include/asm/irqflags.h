/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * arch/ubicom32/include/asm/irqflags.h
 *   Raw implementation of local IRQ functions.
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
#ifndef _ASM_UBICOM32_IRQFLAGS_H
#define _ASM_UBICOM32_IRQFLAGS_H

#include <asm/pic.h>

/*
 * raw_local_irq_enable()
 *	Enable interrupts for this thread.
 */
static inline void arch_local_irq_enable(void)
{
	pic_local_irq_enable();
}

static inline void arch_local_irq_disable(void)
{
	pic_local_irq_disable();
}

static inline unsigned long arch_local_save_flags(void)
{
	return pic_local_irq_is_disabled();
}

static inline unsigned long arch_local_irq_save(void)
{
	return pic_local_irq_save();
}

static inline void arch_local_irq_restore(unsigned long flags)
{
	pic_local_irq_restore(flags);
}

static inline int arch_irqs_disabled_flags(unsigned long flags)
{
	return flags;
}

static inline int arch_irqs_disabled(void)
{
	return arch_irqs_disabled_flags(arch_local_save_flags());
}

#endif /* _ASM_UBICOM32_IRQFLAGS_H */
