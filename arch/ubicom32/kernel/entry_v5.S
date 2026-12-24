/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * arch/ubicom32/kernel/returns_v5.S
 *	Implements return from function for Version 5 architecture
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
#include <linux/sys.h>
#include <linux/linkage.h>
#include <generated/asm-offsets.h>
#include <asm/ubicom32.h>
#include <asm/thread_info.h>

/*
 * __begin_restore_context()
 *	Restore most of the context from sp (struct pt_reg *)
 *
 * This *can* be called without the global lock (because sp is
 * not restored!). 
 */
.macro __begin_restore_context
	move.4	d0, PT_D0(sp)
	move.4	d1, PT_D1(sp)
	move.4	d2, PT_D2(sp)
	move.4	d3, PT_D3(sp)
	move.4	d4, PT_D4(sp)
	move.4	d5, PT_D5(sp)
	move.4	d6, PT_D6(sp)
	move.4	d7, PT_D7(sp)
	move.4	d8, PT_D8(sp)
	move.4	d9, PT_D9(sp)
	move.4	d10, PT_D10(sp)
	move.4	d11, PT_D11(sp)
	move.4	d12, PT_D12(sp)
	move.4	d13, PT_D13(sp)
	move.4	d14, PT_D14(sp)
	move.4	d15, PT_D15(sp)
	move.4	a0, PT_A0(sp)
	move.4	a1, PT_A1(sp)
	move.4	a2, PT_A2(sp)
	move.4	a3, PT_A3(sp)
	move.4	a4, PT_A4(sp)
	move.4	a5, PT_A5(sp)
	move.4	a6, PT_A6(sp)
	move.4	acc0_hi, PT_ACC0HI(sp)
	move.4	acc0_lo, PT_ACC0LO(sp)
	move.4	mac_rc16, PT_MAC_RC16(sp)
	move.4	acc1_hi, PT_ACC1HI(sp)
	move.4	acc1_lo, PT_ACC1LO(sp)
	move.4	source3, PT_SOURCE3(sp)
	move.4	int_mask0, PT_INT_MASK0(sp)
	move.4	int_mask1, PT_INT_MASK1(sp)
	move.4	int_mask2, PT_INT_MASK2(sp)
.endm

/*
 * pic_thread_enable_interrupts()
 *	An assembly version of the enable interrupts function.
 *
 * The stack is fair game but all registers MUST be preserved.
 */
.macro pic_thread_enable_interrupts
	move.4	-4(sp)++, a3	; Push a3

	/*
	 * Get the value of the pic_soft_irq_mask
	 */
	moveai	a3, #%hi(pic_soft_irq_mask)
	move.4	a3, %lo(pic_soft_irq_mask)(a3)

	/*
	 * Now re-enable interrupts for this thread and then
	 * wakeup the PIC.
	 */
	tbclr	scratchpad1, scratchpad1
	move.4	int_set0, a3

	/*
	 * Restore the registers.
	 */
	move.4	a3, (sp)4++
.endm

/*
 * __sysret_lock()
 *	Obtain the sysret lock registers (scratchpad5)
 */
.macro __sysret_lock
1:	bset scratchpad5, scratchpad5, #1
	jmpne.f	1b
.endm

/*
 * __sysret_unlock_and_return()
 *	Return by using sysret instruction. scratchpad5 is the lock that will be
 *	cleared by the instruction. scratchpad4 holds the return address.
 */
.macro __sysret_unlock_and_return
	sysret	scratchpad5, scratchpad4	; return and clear the lock
.endm
/*
 * __complete_restore_context()
 *	Complete the restoration.
 *
 * The CSR must come after the sysret_lock is acquired since
 * acquiring the lock modifies the CSR.
 */
.macro __complete_restore_context
	move.4	scratchpad4, PT_PC(sp)
	move.4	csr, PT_CSR(sp)
	move.4  ucsr, PT_UCSR(sp)
	setcsr_flush	0
	move.4	sp, PT_SP(sp)
.endm

/*
 * ret_from_interrupt_to_kernel()
 *	RFI function that is where PIC preempted tasks return to if the thread was
 *	in kernel space.
 */
	.section .text, "ax", @progbits
	.global ret_from_interrupt_to_kernel
ret_from_interrupt_to_kernel:

	/*
	 * The following sequence is designed so that local irqs
	 * are only enabled after the global sysret lock is acquired.
	 * This means that we will safely exit the interrupt handler
	 * even if the system has a stuck irq line.
	 */
	__begin_restore_context			; Restore the thread context
	__sysret_lock				; Enter critical section
	pic_thread_enable_interrupts		; enable the threads interrupts
	__complete_restore_context		; Restore the thread context
	__sysret_unlock_and_return		;

/*
 * ret_from_interrupt_to_user()
 *	Return from an interrupt, a trap or a page fault to user mode.
 *
 * ret_from_signal_to_preempted_user() is the end of rt_sigreturn() if the
 * signal was delivered here.
 */
	.section .text, "ax", @progbits
	.global ret_from_interrupt_to_user
	.global ret_from_signal_to_preempted_user
ret_from_interrupt_to_user:
ret_from_signal_to_preempted_user:
	move.4	d0, sp
	call	a5, exit_to_user_mode_prepare	; Returns with interrupts off
	__begin_restore_context			; Restore the thread context
	__sysret_lock				; Enter critical section
	pic_thread_enable_interrupts		; enable the threads interrupts
	__complete_restore_context		; Restore the thread context
	__sysret_unlock_and_return
	.size ret_from_interrupt_to_user, . - ret_from_interrupt_to_user
