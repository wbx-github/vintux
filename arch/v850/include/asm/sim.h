/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_SIM_H
#define _ASM_V850_SIM_H

/*
 * Machine-dependent defs for the GDB V850E simulator
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#define CPU_ARCH		"v850e"
#define CPU_MODEL		"v850e"
#define CPU_MODEL_LONG		"NEC V850E"
#define PLATFORM		"gdb/v850e"
#define PLATFORM_LONG		"GDB V850E simulator"

/* also used in the linker script */
#define RAM_ADDR		0x8F000000
#define RAM_SIZE		0x03000000

/*
 * R0 RAM, used for a few variables that must be accessible with a load
 * instruction relative to r0, i.e. with a signed 16-bit displacement. On
 * real processors this usually is on-chip RAM.
 */
#define R0_RAM_DISP		(-0x1000)

#define NUM_CPU_IRQS		6

#endif /* _ASM_V850_SIM_H */
