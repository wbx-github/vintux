/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Low-level system-call handling, trap handlers, and context-switching
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#include <linux/linkage.h>
#include <linux/errno.h>
#include <asm/asm-offsets.h>
#include <asm/entry.h>
#include <asm/thread_info.h>
#include <asm/unistd.h>

/* The offset of the struct pt_regs in a state-save-frame on the stack. */
#define PTO	STATE_SAVE_PT_OFFSET

/* Call a function, that can be out of the range of jarl. */
	.macro	CALL func
	mov	hilo(\func), r10
	jarl	.Lcall\@, lp
.Lcall\@:
	add	4, lp
	jmp	[r10]
	.endm

/*
 * Switch to the kernel stack if necessary, and push the whole register state
 * in the form of a state-save-frame. Interrupts are disabled by the CPU.
 *
 * The vectors can't reach the handlers with a direct jump, so they have saved
 * the stack pointer to SP_SAVE and used that register for the jump.
 *
 * r1, r19 and ep are clobbered, r16 is the current task afterwards.
 */
	.macro	SAVE_ALL sp_save, pc, psw
	tst1	0, KM_DISP[r0]		// See if already in kernel mode.
	bz	1f
	ld.w	\sp_save[r0], sp	// ... yes, use saved SP.
	br	2f
1:	ld.w	KSP_DISP[r0], sp	// ... no, switch to kernel stack.
2:	addi	-STATE_SAVE_SIZE, sp, sp
	st.w	ep, PTO+PT_GPR(GPR_EP)[sp]
	mov	sp, ep
	sst.w	r1, PTO+PT_GPR(1)[ep]
	sst.w	r2, PTO+PT_GPR(2)[ep]
	sst.w	r4, PTO+PT_GPR(4)[ep]
	sst.w	r5, PTO+PT_GPR(5)[ep]
	sst.w	r6, PTO+PT_GPR(6)[ep]
	sst.w	r7, PTO+PT_GPR(7)[ep]
	sst.w	r8, PTO+PT_GPR(8)[ep]
	sst.w	r9, PTO+PT_GPR(9)[ep]
	sst.w	r10, PTO+PT_GPR(10)[ep]
	sst.w	r11, PTO+PT_GPR(11)[ep]
	sst.w	r12, PTO+PT_GPR(12)[ep]
	sst.w	r13, PTO+PT_GPR(13)[ep]
	sst.w	r14, PTO+PT_GPR(14)[ep]
	sst.w	r15, PTO+PT_GPR(15)[ep]
	sst.w	r16, PTO+PT_GPR(16)[ep]
	sst.w	r17, PTO+PT_GPR(17)[ep]
	sst.w	r18, PTO+PT_GPR(18)[ep]
	sst.w	r19, PTO+PT_GPR(19)[ep]
	sst.w	r20, PTO+PT_GPR(20)[ep]
	sst.w	r21, PTO+PT_GPR(21)[ep]
	sst.w	r22, PTO+PT_GPR(22)[ep]
	sst.w	r23, PTO+PT_GPR(23)[ep]
	sst.w	r24, PTO+PT_GPR(24)[ep]
	sst.w	r25, PTO+PT_GPR(25)[ep]
	sst.w	r26, PTO+PT_GPR(26)[ep]
	sst.w	r27, PTO+PT_GPR(27)[ep]
	sst.w	r28, PTO+PT_GPR(28)[ep]
	sst.w	r29, PTO+PT_GPR(29)[ep]
	sst.w	lp, PTO+PT_GPR(GPR_LP)[ep]
	stsr	\pc, r19
	sst.w	r19, PTO+PT_PC[ep]
	stsr	\psw, r19
	sst.w	r19, PTO+PT_PSW[ep]
	stsr	SR_CTPC, r19
	sst.w	r19, PTO+PT_CTPC[ep]
	stsr	SR_CTPSW, r19
	sst.w	r19, PTO+PT_CTPSW[ep]
	stsr	SR_CTBP, r19
	sst.w	r19, PTO+PT_CTBP[ep]
	mov	-1, r19			// Not a system call.
	sst.w	r19, PTO+PT_GPR(0)[ep]
	ld.w	\sp_save[r0], r19	// Remember old SP.
	sst.w	r19, PTO+PT_GPR(GPR_SP)[ep]
	ld.b	KM_DISP[r0], r19	// Remember old kernel mode.
	sst.w	r19, PTO+PT_KERNEL_MODE[ep]
	mov	1, r19			// Now definitely in kernel mode.
	st.b	r19, KM_DISP[r0]
	ld.w	CURRENT_DISP[r0], r16
	.endm

	.text

/*
 * User trap.
 *
 * Trap 0 is a `short' system call:
 *   Syscall number in r12, args in r6-r9
 *   Return value in r10
 * Trap 1 is a `long' system call, with the other args in r13-r14.
 * There is no need to distinguish them here.
 */
SYM_CODE_START(trap)
	SAVE_ALL ENTRY_SP_DISP, SR_EIPC, SR_EIPSW
	stsr	SR_ECR, r19		// Find out which trap it was.
	ei
	// Convert the 0x40 - 0x5f range of ECR numbers into 0 - 31, and chop
	// off the NMI data in the upper 16 bits.
	shl	27, r19
	shr	27, r19
	cmp	1, r19
	bh	bad_trap

	st.w	r12, PTO+PT_GPR(0)[sp]
	addi	-ENOSYS, r0, r19	// for an invalid number, or a tracer
	st.w	r19, PTO+PT_GPR(GPR_RVAL)[sp]
	ld.w	TASK_TI_FLAGS[r16], r19
	andi	_TIF_SYSCALL_WORK, r19, r0
	bnz	trace_enter

do_syscall:
	mov	__NR_syscalls, r19
	cmp	r19, r12
	bnl	syscall_exit
	shl	2, r12
	mov	hilo(sys_call_table), r19
	add	r12, r19
	ld.w	0[r19], r19
	st.w	r13, 0[sp]		// arg 5
	st.w	r14, 4[sp]		// arg 6
	mov	hilo(1f), lp
	jmp	[r19]
1:	st.w	r10, PTO+PT_GPR(GPR_RVAL)[sp]

syscall_exit:
	ld.w	TASK_TI_FLAGS[r16], r19
	andi	_TIF_SYSCALL_WORK, r19, r0
	bz	ret_from_exception
	movea	PTO, sp, r6
	CALL	do_syscall_trace_leave
	br	ret_from_exception

trace_enter:
	movea	PTO, sp, r6
	CALL	do_syscall_trace_enter
	mov	r10, r12		// may be changed, like the args
	ld.w	PTO+PT_GPR(6)[sp], r6
	ld.w	PTO+PT_GPR(7)[sp], r7
	ld.w	PTO+PT_GPR(8)[sp], r8
	ld.w	PTO+PT_GPR(9)[sp], r9
	ld.w	PTO+PT_GPR(13)[sp], r13
	ld.w	PTO+PT_GPR(14)[sp], r14
	br	do_syscall

bad_trap:
	mov	r19, r6
	movea	PTO, sp, r7
	CALL	do_trap
	br	ret_from_exception
SYM_CODE_END(trap)

/*
 * Hardware maskable interrupts.
 */
SYM_CODE_START(irq)
	SAVE_ALL ENTRY_SP_DISP, SR_EIPC, SR_EIPSW
	// The interrupts are encoded as multiples of 0x10, starting at 0x80.
	// Clear the upper 16 bits, which hold NMI info.
	stsr	SR_ECR, r6
	shl	16, r6
	shr	20, r6
	add	-8, r6
	movea	PTO, sp, r7
	CALL	do_IRQ
	br	ret_from_exception
SYM_CODE_END(irq)

/*
 * Debug trap / illegal-instruction exception
 */
SYM_CODE_START(dbtrap)
	SAVE_ALL ENTRY_SP_DISP, SR_DBPC, SR_DBPSW
	movea	PTO, sp, r6
	CALL	do_dbtrap
	br	ret_from_exception
SYM_CODE_END(dbtrap)

/*
 * Hardware non-maskable interrupts, they do not return.
 */
SYM_CODE_START(nmi)
	SAVE_ALL NMI_ENTRY_SP_DISP, SR_FEPC, SR_FEPSW
	stsr	SR_ECR, r6
	shr	20, r6			// NMI code in bits 20-24
	movea	PTO, sp, r7
	CALL	do_nmi
1:	br	1b
SYM_CODE_END(nmi)

/*
 * This is the initial entry point for a new child thread, it is `returned to'
 * from __switch_to. copy_thread() has set r20 and r21.
 */
SYM_CODE_START(ret_from_fork)
	mov	r10, r6			// __switch_to returns the prev task.
	CALL	schedule_tail
	cmp	r0, r20			// kernel thread?
	bz	ret_from_exception
	mov	r21, r6
	mov	hilo(ret_from_exception), lp
	jmp	[r20]
SYM_CODE_END(ret_from_fork)

/*
 * Restore register state from the state-save-frame on the stack, switch back
 * to the user stack if necessary, and return from the trap/interrupt.
 */
SYM_CODE_START(ret_from_exception)
	di
	ld.b	PTO+PT_KERNEL_MODE[sp], r19
	cmp	r0, r19			// See if returning to kernel mode,
	bnz	restore_all		// ... if so, skip resched &c.

	ld.w	TASK_TI_FLAGS[r16], r19
	andi	_TIF_WORK_MASK, r19, r0
	bz	1f
	movea	PTO, sp, r6
	CALL	do_work_pending	// returns with interrupts disabled

1:	st.b	r0, KM_DISP[r0]		// Now officially in user mode.
	addi	STATE_SAVE_SIZE, sp, r19
	st.w	r19, KSP_DISP[r0]	// Save the kernel stack pointer.

restore_all:
	// reti has to use EIPC and EIPSW, however we came here: another task
	// could have been running in between.
	movea	PSW_EP | PSW_ID, r0, r19
	ldsr	r19, SR_PSW
	mov	sp, ep
	sld.w	PTO+PT_PC[ep], r19
	ldsr	r19, SR_EIPC
	sld.w	PTO+PT_PSW[ep], r19
	ldsr	r19, SR_EIPSW
	sld.w	PTO+PT_CTPC[ep], r19
	ldsr	r19, SR_CTPC
	sld.w	PTO+PT_CTPSW[ep], r19
	ldsr	r19, SR_CTPSW
	sld.w	PTO+PT_CTBP[ep], r19
	ldsr	r19, SR_CTBP
	sld.w	PTO+PT_GPR(1)[ep], r1
	sld.w	PTO+PT_GPR(2)[ep], r2
	sld.w	PTO+PT_GPR(4)[ep], r4
	sld.w	PTO+PT_GPR(5)[ep], r5
	sld.w	PTO+PT_GPR(6)[ep], r6
	sld.w	PTO+PT_GPR(7)[ep], r7
	sld.w	PTO+PT_GPR(8)[ep], r8
	sld.w	PTO+PT_GPR(9)[ep], r9
	sld.w	PTO+PT_GPR(10)[ep], r10
	sld.w	PTO+PT_GPR(11)[ep], r11
	sld.w	PTO+PT_GPR(12)[ep], r12
	sld.w	PTO+PT_GPR(13)[ep], r13
	sld.w	PTO+PT_GPR(14)[ep], r14
	sld.w	PTO+PT_GPR(15)[ep], r15
	sld.w	PTO+PT_GPR(16)[ep], r16
	sld.w	PTO+PT_GPR(17)[ep], r17
	sld.w	PTO+PT_GPR(18)[ep], r18
	sld.w	PTO+PT_GPR(19)[ep], r19
	sld.w	PTO+PT_GPR(20)[ep], r20
	sld.w	PTO+PT_GPR(21)[ep], r21
	sld.w	PTO+PT_GPR(22)[ep], r22
	sld.w	PTO+PT_GPR(23)[ep], r23
	sld.w	PTO+PT_GPR(24)[ep], r24
	sld.w	PTO+PT_GPR(25)[ep], r25
	sld.w	PTO+PT_GPR(26)[ep], r26
	sld.w	PTO+PT_GPR(27)[ep], r27
	sld.w	PTO+PT_GPR(28)[ep], r28
	sld.w	PTO+PT_GPR(29)[ep], r29
	sld.w	PTO+PT_GPR(GPR_LP)[ep], lp
	sld.w	PTO+PT_GPR(GPR_SP)[ep], sp
	sld.w	PTO+PT_GPR(GPR_EP)[ep], ep
	reti
SYM_CODE_END(ret_from_exception)

/*
 * struct task_struct *__switch_to(struct task_struct *prev,
 *				   struct task_struct *next)
 *
 * Only callee-saved registers have to be saved, all others are in the frame of
 * the caller. Returns the previous task. The layout of the frame is known by
 * copy_thread().
 */
SYM_FUNC_START(__switch_to)
	addi	-SWITCH_FRAME_SIZE, sp, sp
	st.w	r2, 0[sp]
	st.w	r20, 4[sp]
	st.w	r21, 8[sp]
	st.w	r22, 12[sp]
	st.w	r23, 16[sp]
	st.w	r24, 20[sp]
	st.w	r25, 24[sp]
	st.w	r26, 28[sp]
	st.w	r27, 32[sp]
	st.w	r28, 36[sp]
	st.w	r29, 40[sp]
	st.w	lp, 44[sp]
	st.w	sp, TASK_KSP[r6]

	mov	r6, r10
	mov	r7, r16
	st.w	r16, CURRENT_DISP[r0]

	ld.w	TASK_KSP[r7], sp
	ld.w	0[sp], r2
	ld.w	4[sp], r20
	ld.w	8[sp], r21
	ld.w	12[sp], r22
	ld.w	16[sp], r23
	ld.w	20[sp], r24
	ld.w	24[sp], r25
	ld.w	28[sp], r26
	ld.w	32[sp], r27
	ld.w	36[sp], r28
	ld.w	40[sp], r29
	ld.w	44[sp], lp
	addi	SWITCH_FRAME_SIZE, sp, sp
	jmp	[lp]
SYM_FUNC_END(__switch_to)
