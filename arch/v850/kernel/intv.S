/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Interrupt vectors
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#include <linux/linkage.h>
#include <asm/entry.h>

/*
 * Jump to an interrupt/trap handler. There is space for 16 bytes. The handlers
 * (defined in entry.S) expect the stack pointer to be saved, so we use sp to
 * do an indirect jump, they are out of the range of jr.
 */
	.macro	VECTOR name, sp_save_disp
	.balign	0x10
	st.w	sp, \sp_save_disp[r0]
	mov	hilo(\name), sp
	jmp	[sp]
	.endm

	.section .intv, "ax"

	mov	hilo(_start), r1		// 0x00 - reset
	jmp	[r1]

	VECTOR	nmi, NMI_ENTRY_SP_DISP		// 0x10 - NMI0
	VECTOR	nmi, NMI_ENTRY_SP_DISP		// 0x20 - NMI1
	VECTOR	nmi, NMI_ENTRY_SP_DISP		// 0x30 - NMI2
	VECTOR	trap, ENTRY_SP_DISP		// 0x40 - TRAP0n
	VECTOR	trap, ENTRY_SP_DISP		// 0x50 - TRAP1n
	VECTOR	dbtrap, ENTRY_SP_DISP		// 0x60 - illegal op / DBTRAP
	.balign	0x10
	.space	0x10				// 0x70

	.rept	NUM_CPU_IRQS			// 0x80 - maskable interrupts
	VECTOR	irq, ENTRY_SP_DISP
	.endr
	.balign	0x10
