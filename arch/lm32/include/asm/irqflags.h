/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_LM32_IRQFLAGS_H
#define _ASM_LM32_IRQFLAGS_H

#ifndef __ASSEMBLER__

/*
 * Bit 0 of the IE register enables interrupts.  Bit 1 (EIE) has the state
 * that eret restores; only entry.S cares about it and sets it just before
 * the eret, so all the other code may overwrite it.
 */
static inline unsigned long arch_local_save_flags(void)
{
	unsigned long flags;

	asm volatile("rcsr	%0, IE" : "=r" (flags) : : "memory");
	return flags & 1;
}

static inline void arch_local_irq_restore(unsigned long flags)
{
	asm volatile("wcsr	IE, %0" : : "r" (flags) : "memory");
}

static inline void arch_local_irq_disable(void)
{
	asm volatile("wcsr	IE, r0" : : : "memory");
}

static inline void arch_local_irq_enable(void)
{
	arch_local_irq_restore(1);
}

static inline unsigned long arch_local_irq_save(void)
{
	unsigned long flags = arch_local_save_flags();

	arch_local_irq_disable();
	return flags;
}

static inline bool arch_irqs_disabled_flags(unsigned long flags)
{
	return !(flags & 1);
}

static inline bool arch_irqs_disabled(void)
{
	return arch_irqs_disabled_flags(arch_local_save_flags());
}

#endif /* __ASSEMBLER__ */

#endif /* _ASM_LM32_IRQFLAGS_H */
