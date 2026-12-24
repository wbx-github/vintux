/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2017-2024 Kalray Inc.
 * Author(s): Clement Leger
 *            Jonathan Borne
 */

#ifndef _ASM_KVX_SMP_H
#define _ASM_KVX_SMP_H

#include <linux/cpumask.h>
#include <linux/irqreturn.h>
#include <linux/linkage.h>

#include <asm/sfr.h>

#ifdef CONFIG_SMP

extern void set_smp_cross_call(void (*)(const struct cpumask *, unsigned int));

/* Hook for the generic smp_call_function_many() routine. */
void arch_send_call_function_ipi_mask(struct cpumask *mask);

/* Hook for the generic smp_call_function_single() routine. */
void arch_send_call_function_single_ipi(int cpu);

void smp_init_cpus(void);

asmlinkage void start_kernel_secondary(void);

#define raw_smp_processor_id() ((int) \
	((kvx_sfr_get(PCR) & KVX_SFR_PCR_PID_MASK) \
					>> KVX_SFR_PCR_PID_SHIFT))

#define flush_cache_vmap(start, end)		do { } while (0)
#define flush_cache_vunmap(start, end)		do { } while (0)
extern void handle_IPI(unsigned long ops);
void kvx_ipi_ctrl_legacy_init(void);

#else

static inline void smp_init_cpus(void) {}
static inline void kvx_ipi_ctrl_legacy_init(void) {}

#endif /* CONFIG_SMP */

#endif
