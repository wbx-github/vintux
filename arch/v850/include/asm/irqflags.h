/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_IRQFLAGS_H
#define _ASM_V850_IRQFLAGS_H

#include <linux/types.h>
#include <linux/stringify.h>
#include <asm/ptrace.h>

static inline unsigned long arch_local_save_flags(void)
{
	unsigned long flags;

	__asm__ __volatile__("stsr %1, %0" : "=r" (flags) : "i" (SR_PSW));
	return flags;
}

static inline void arch_local_irq_disable(void)
{
	__asm__ __volatile__("di" : : : "memory");
}

static inline void arch_local_irq_enable(void)
{
	__asm__ __volatile__("ei" : : : "memory");
}

static inline unsigned long arch_local_irq_save(void)
{
	unsigned long flags = arch_local_save_flags();

	arch_local_irq_disable();
	return flags;
}

static inline void arch_local_irq_restore(unsigned long flags)
{
	__asm__ __volatile__("ldsr %0, %1"
			     : : "r" (flags), "i" (SR_PSW) : "cc", "memory");
}

static inline bool arch_irqs_disabled_flags(unsigned long flags)
{
	return flags & PSW_ID;
}

static inline bool arch_irqs_disabled(void)
{
	return arch_irqs_disabled_flags(arch_local_save_flags());
}

#endif /* _ASM_V850_IRQFLAGS_H */
