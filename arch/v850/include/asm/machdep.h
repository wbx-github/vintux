/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_MACHDEP_H
#define _ASM_V850_MACHDEP_H

/*
 * Machine-dependent definitions
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#ifdef CONFIG_V850E_SIM
#include <asm/sim.h>
#endif

#ifndef __ASSEMBLER__

#include <linux/init.h>

/* to be provided by the machine */
void __init mach_early_setup(void);
void __init mach_init_irqs(void);
void __init mach_time_init(void);
unsigned long mach_clock_usecs(void);

#endif /* !__ASSEMBLER__ */

#endif /* _ASM_V850_MACHDEP_H */
