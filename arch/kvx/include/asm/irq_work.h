/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2017-2023 Kalray Inc.
 * Author(s): Julian Vetter
 */
#ifndef _ASM_KVX_IRQ_WORK_H
#define _ASM_KVX_IRQ_WORK_H

#include <linux/types.h>

#ifdef CONFIG_SMP
bool arch_irq_work_has_interrupt(void);
void arch_irq_work_raise(void);
#else
/* Without the IPI controller, the irq work is run from the timer interrupt */
static inline bool arch_irq_work_has_interrupt(void)
{
	return false;
}
#endif

#endif /* _ASM_KVX_IRQ_WORK_H */
