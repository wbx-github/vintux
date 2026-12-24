/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * arch/ubicom32/kernel/ubicom32_syscall.S
 *	System call entry and exit, start of new threads and signal trampoline.
 *
 * (C) Copyright 2009, 2010 Ubicom, Inc.
 */
#include <linux/sys.h>
#include <linux/linkage.h>
#include <linux/unistd.h>

#include <asm/ubicom32.h>
#include <asm/thread_info.h>
#include <asm/thread-asm.h>
#include <asm/ptrace.h>
#include <generated/asm-offsets.h>

/*
 * system_call()
 *	Entry point of the syscall instruction, at a fixed address in the OCM.
 *
 * On entry:
 *	d8 = system call number, d0 - d5 = arguments, a5 = return address,
 *	sp = user stack.
 *
 * The user stack is replaced by the kernel stack while the atomic lock keeps
 * the PIC thread from preempting this thread.
 */
	.section .syscall_entry.text, "ax", @progbits
	.global system_call
system_call:
	moveai	a3, #%hi(sw_ksp)
	lea.1	a3, %lo(sw_ksp)(a3)
	atomic_lock_acquire
	thread_get_self d15			; Load current thread number
	call a4, __system_call_bottom_half
	.size system_call, . - system_call

	.section .text, "ax", @progbits
__system_call_bottom_half:
	move.4	a3, (a3, d15)			; a3 = sw_ksp[d15]
	movei	d15, #(ASM_THREAD_SIZE - 8 - PT_SIZE)
	lea.1	a4, (a3, d15)			; a4 = pt_regs on the kernel stack
	move.4	PT_A7(a4), a7			; Save the user stack pointer
	move.4	PT_FRAME_TYPE(a4), #-1		; UBICOM32_FRAME_TYPE_SYSCALL
	move.4	sp, a4				; Change to the kernel stack
	atomic_lock_release

	/*
	 * d6, d7, d9, d15, a3, a4, the accumulators and source3 are clobbered by
	 * a system call.
	 */
	move.4	PT_A0(sp), a0
	move.4	PT_A1(sp), a1
	move.4	PT_A2(sp), a2
	move.4	PT_A5(sp), a5
	move.4	PT_A6(sp), a6
	move.4	PT_PC(sp), a5			; The return address is in a5
	move.4	PT_D10(sp), d10
	move.4	PT_D11(sp), d11
	move.4	PT_D12(sp), d12
	move.4	PT_D13(sp), d13
	move.4	PT_D14(sp), d14
	move.4	PT_D0(sp), d0
	move.4	PT_ORIGINAL_D0(sp), d0
	move.4	PT_D1(sp), d1
	move.4	PT_D2(sp), d2
	move.4	PT_D3(sp), d3
	move.4	PT_D4(sp), d4
	move.4	PT_D5(sp), d5
	move.4	PT_D8(sp), d8

	btst	TI_FLAGS(a3), #TIF_SYSCALL_TRACE
	jmpne.f .Lsystem_call__trace
.Lsystem_call__trace_complete:

	cmpi	d8, #0
	jmplt.f 3f
	cmpi	d8, #__NR_syscalls
	jmplt.t	4f
3:	moveai	a4, #%hi(sys_ni_syscall)
	lea.1	a4, %lo(sys_ni_syscall)(a4)
	jmpt.t	5f
4:	moveai	a3, #%hi(sys_call_table)
	lea.1	a3, %lo(sys_call_table)(a3)
	move.4	a4, (a3, d8)			; a4 = sys_call_table[d8]
5:	moveai	a5, #%hi(syscall_exit)		; Return to syscall_exit
	lea.1	a5, %lo(syscall_exit)(a5)
	cmpi	d8, #__NR_rt_sigreturn
	jmpeq.f	6f
	calli	a3, 0(a4)

	/*
	 * d1 of rt_sigreturn() tells if the signal arrived in an interrupt, a
	 * trap or a page fault.  All registers have to be restored then.
	 */
6:	cmpi	d1, #1
	jmpne.t	7f
	moveai	a5, #%hi(ret_from_signal_to_preempted_user)
	lea.1	a5, %lo(ret_from_signal_to_preempted_user)(a5)
7:	calli	a3, 0(a4)

.Lsystem_call__trace:
	move.4	d0, sp
	call	a5, syscall_trace_enter
	move.4	d0, PT_D0(sp)			; The tracer may change these
	move.4	d1, PT_D1(sp)
	move.4	d2, PT_D2(sp)
	move.4	d3, PT_D3(sp)
	move.4	d4, PT_D4(sp)
	move.4	d5, PT_D5(sp)
	move.4	d8, PT_D8(sp)
	jmpt.t .Lsystem_call__trace_complete
	.size __system_call_bottom_half, . - __system_call_bottom_half

/*
 * syscall_exit()
 *	Return to user mode, d0 is the result of the system call.
 */
	.global syscall_exit
syscall_exit:
	move.4	PT_D0(sp), d0
	movei	d9, #(~(ASM_THREAD_SIZE-1))
	and.4	a1, sp, d9			; a1 = thread_info
	btst	TI_FLAGS(a1), #TIF_SYSCALL_TRACE
	jmpeq.t	1f
	move.4	d0, sp
	call	a5, syscall_trace_leave
1:	move.4	d0, sp
	call	a5, exit_to_user_mode_prepare	; Returns with interrupts off

	move.4	d0, PT_D0(sp)
	move.4	d1, PT_D1(sp)
	move.4	d2, PT_D2(sp)
	move.4	d3, PT_D3(sp)
	move.4	d4, PT_D4(sp)
	move.4	d5, PT_D5(sp)
	move.4	d8, PT_D8(sp)
	move.4	d10, PT_D10(sp)
	move.4	d11, PT_D11(sp)
	move.4	d12, PT_D12(sp)
	move.4	d13, PT_D13(sp)
	move.4	d14, PT_D14(sp)
	move.4	a0, PT_A0(sp)
	move.4	a1, PT_A1(sp)
	move.4	a2, PT_A2(sp)
	move.4	a5, PT_PC(sp)
	move.4	a6, PT_A6(sp)
	move.4	PT_FRAME_TYPE(sp), #0		; UBICOM32_FRAME_TYPE_INVALID

	/*
	 * The PIC thread does not touch this thread while the sysret lock is
	 * held.  So interrupts can be enabled before the stack is changed.
	 */
1:	bset	scratchpad5, scratchpad5, #1
	jmpne.f	1b
	moveai	a3, #%hi(pic_soft_irq_mask)
	move.4	a3, %lo(pic_soft_irq_mask)(a3)
	tbclr	scratchpad1, scratchpad1
	move.4	int_set0, a3			; Let the PIC thread look again
	move.4	a7, PT_A7(sp)
	bset	csr, csr, #UBICOM32_CSR_PREV_PRIV_BIT
	setcsr_flush 0
	move.4	scratchpad4, a5
	sysret	scratchpad5, scratchpad4	; return and clear the lock
	bkpt #-1				; we will never get here
	.size syscall_exit, . - syscall_exit

/*
 * ret_from_fork()
 *	First code of a new user thread, d0 is the previous task.
 */
	.global ret_from_fork
ret_from_fork:
	call	a5, schedule_tail
	move.4	d0, #0
	call	a3, syscall_exit
	.size ret_from_fork, . - ret_from_fork

/*
 * ret_from_kernel_thread()
 *	First code of a new kernel thread, d10 is the function and d11 its
 *	argument.  The function returns after a successful kernel_execve().
 */
	.global ret_from_kernel_thread
ret_from_kernel_thread:
	call	a5, schedule_tail
	move.4	d0, d11
	movea	a4, d10
	calli	a5, 0(a4)
	move.4	d0, #0
	call	a3, syscall_exit
	.size ret_from_kernel_thread, . - ret_from_kernel_thread

/*
 * signal_trampoline()
 *	Copied to the user stack.
 *
 * NOTE: the size of 6 instructions is part of struct rt_sigframe.
 */
	.global signal_trampoline
signal_trampoline:
	movea	a4, d3				; signal handler
	calli	a5, 0(a4)
	move.4	d8, (sp)			; d8 (syscall #) = rt_syscall
	move.4	d1, 4(sp)			; d1 = ret_via_interrupt
	syscall a5
	nop
	.size signal_trampoline, . - signal_trampoline

/*
 * sys_rt_sigreturn()
 *	Pass the pt_regs, keep the return address in a5.
 */
	.global sys_rt_sigreturn
sys_rt_sigreturn:
	move.4	d0, sp
	call	a3, do_rt_sigreturn
	.size sys_rt_sigreturn, . - sys_rt_sigreturn
