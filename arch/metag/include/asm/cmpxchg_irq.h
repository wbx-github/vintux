/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __ASM_METAG_CMPXCHG_IRQ_H
#define __ASM_METAG_CMPXCHG_IRQ_H

#include <linux/irqflags.h>

static inline unsigned long xchg_u32(volatile u32 *m, unsigned long val)
{
	unsigned long flags, retval;

	raw_local_irq_save(flags);
	retval = *m;
	*m = val;
	raw_local_irq_restore(flags);
	return retval;
}

static inline unsigned long __cmpxchg_u32(volatile int *m, unsigned long old,
					  unsigned long new)
{
	__u32 retval;
	unsigned long flags;

	raw_local_irq_save(flags);
	retval = *m;
	if (retval == old)
		*m = new;
	raw_local_irq_restore(flags);       /* implies memory barrier  */
	return retval;
}

#endif /* __ASM_METAG_CMPXCHG_IRQ_H */
