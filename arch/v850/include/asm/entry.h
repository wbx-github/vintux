/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_ENTRY_H
#define _ASM_V850_ENTRY_H

/*
 * Definitions used by low-level trap handlers
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#include <asm/machdep.h>
#include <asm/ptrace.h>

/*
 * Variables used by the kernel trap/interrupt code, at a time when there are
 * no spare registers, and we can't depend on the value of the stack pointer.
 * They are accessed relative to r0.
 */
/* Kernel stack pointer, to be used when coming from user mode. */
#define KSP_DISP		(R0_RAM_DISP + 0)
/* 1 if in kernel mode, 0 if in user mode. */
#define KM_DISP			(R0_RAM_DISP + 4)
/* The current task, user space can use r16. */
#define CURRENT_DISP		(R0_RAM_DISP + 8)
/* Where the vectors save the stack pointer. NMIs have their own location. */
#define ENTRY_SP_DISP		(R0_RAM_DISP + 12)
#define NMI_ENTRY_SP_DISP	(R0_RAM_DISP + 16)

/*
 * A state save frame is a struct pt_regs preceded by some space for
 * the arguments of a function: the 5th and the 6th one are on the stack.
 */
#define STATE_SAVE_PT_OFFSET	(6 * 4)
#define STATE_SAVE_SIZE		(PT_SIZE + STATE_SAVE_PT_OFFSET)

/* callee-saved registers on the stack of a task that is not running */
#define SWITCH_FRAME_SIZE	(12 * 4)

#endif /* _ASM_V850_ENTRY_H */
