/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Exception entry and exit, task switch.
 *
 * All exceptions, system calls and interrupts included, go the same way:
 * they save a complete struct pt_regs on the kernel stack of the current
 * task, call a C function and return through ret_from_exception.  Nothing
 * is ever written to a user stack.
 *
 * lm32 code expects sp to point to a free word, so the struct pt_regs of a
 * frame starts at sp + 4.
 */

#include <linux/linkage.h>
#include <asm/asm-offsets.h>
#include <asm/ptrace.h>
#include <asm/thread_info.h>
#include "switch_frame.h"

/* exception numbers, "LatticeMico32 Processor Reference Manual" */
#define EXC_RESET		0
#define EXC_BREAKPOINT		1
#define EXC_INSN_BUS_ERROR	2
#define EXC_WATCHPOINT		3
#define EXC_DATA_BUS_ERROR	4
#define EXC_DIVIDE_BY_ZERO	5
#define EXC_INTERRUPT		6
#define EXC_SYSTEM_CALL		7

/* offset of a struct pt_regs member from sp */
#define F(reg)		(PT_##reg + 4)
#define FRAME_SIZE	(PT_SIZE + 4)

/*
 * There is no spare register at an exception entry, except for r0: it is
 * an ordinary register that only by convention holds zero.  Interrupts are
 * off until it does again.
 */
	.data
	.balign 4
entry_state:
/* the kernel stack for an entry from user mode; &entry_state in the kernel */
#define ES_KSP		0
	.word	entry_state
/* r1 and sp of the interrupted code, for the first few instructions */
#define ES_R1		4
	.word	0
#define ES_SP		8
	.word	0

/*
 * The vector table: eight instructions for each exception.
 *
 * It has to be aligned to 512 bytes, although it has only 256: CPUs from the
 * version with an MMU on (Milkymist, LiteX) have room for 16 exceptions and
 * ignore bit 8 of EBA and DEBA, even if they are built without the MMU.
 */
	.macro	vector number
	mvhi	r0, hi(entry_state)
	ori	r0, r0, lo(entry_state)
	sw	(r0+ES_R1), r1
	mvi	r1, \number
	bi	exception_entry
	nop
	nop
	nop
	.endm

	.section ".exception.text", "ax"
	.balign	512
ENTRY(exception_vectors)
	vector	EXC_RESET
	vector	EXC_BREAKPOINT
	vector	EXC_INSN_BUS_ERROR
	vector	EXC_WATCHPOINT
	vector	EXC_DATA_BUS_ERROR
	vector	EXC_DIVIDE_BY_ZERO
	vector	EXC_INTERRUPT
	vector	EXC_SYSTEM_CALL

/* r0 = &entry_state, r1 = exception number */
exception_entry:
	sw	(r0+ES_SP), sp
	lw	sp, (r0+ES_KSP)
	be	sp, r0, 1f

	/* from user mode: we are on the kernel stack now */
	sw	(r0+ES_KSP), r0
	addi	sp, sp, -FRAME_SIZE
	sw	(sp+F(R2)), r2
	mvi	r2, PT_MODE_USER
	bi	2f

1:	/* from the kernel: continue on its stack */
	lw	sp, (r0+ES_SP)
	addi	sp, sp, -FRAME_SIZE
	sw	(sp+F(R2)), r2
	mvi	r2, PT_MODE_KERNEL

2:	/*
	 * mvi is addi with r0, which is not zero: r2 has the mode plus
	 * &entry_state.
	 */
	sub	r2, r2, r0
	sw	(sp+F(MODE)), r2
	lw	r2, (r0+ES_R1)
	sw	(sp+F(R1)), r2
	lw	r2, (r0+ES_SP)
	sw	(sp+F(SP)), r2
	xor	r0, r0, r0

	sw	(sp+F(R0)), r0
	sw	(sp+F(R3)), r3
	sw	(sp+F(R4)), r4
	sw	(sp+F(R5)), r5
	sw	(sp+F(R6)), r6
	sw	(sp+F(R7)), r7
	sw	(sp+F(R8)), r8
	sw	(sp+F(R9)), r9
	sw	(sp+F(R10)), r10
	sw	(sp+F(R11)), r11
	sw	(sp+F(R12)), r12
	sw	(sp+F(R13)), r13
	sw	(sp+F(R14)), r14
	sw	(sp+F(R15)), r15
	sw	(sp+F(R16)), r16
	sw	(sp+F(R17)), r17
	sw	(sp+F(R18)), r18
	sw	(sp+F(R19)), r19
	sw	(sp+F(R20)), r20
	sw	(sp+F(R21)), r21
	sw	(sp+F(R22)), r22
	sw	(sp+F(R23)), r23
	sw	(sp+F(R24)), r24
	sw	(sp+F(R25)), r25
	sw	(sp+F(GP)), gp
	sw	(sp+F(FP)), fp
	sw	(sp+F(RA)), ra
	sw	(sp+F(EA)), ea
	sw	(sp+F(BA)), ba
	rcsr	r3, IE
	sw	(sp+F(IE)), r3
	mvi	r3, NO_SYSCALL
	sw	(sp+F(SYSCALLNO)), r3

	/* r1 is the exception number plus &entry_state for the same reason */
	mvhi	r3, hi(entry_state)
	ori	r3, r3, lo(entry_state)
	sub	r2, r1, r3
	addi	r1, sp, 4

	mvi	r3, EXC_SYSTEM_CALL
	be	r2, r3, 3f
	mvi	r3, EXC_INTERRUPT
	be	r2, r3, 4f
	calli	do_exception
	bi	ret_from_exception
3:
	calli	do_syscall
	bi	ret_from_exception
4:
	calli	do_irq
	/* fall through */

/*
 * Restore the registers from the frame at sp and return from the exception.
 * Interrupts are off.
 */
ret_from_exception:
	lw	r1, (sp+F(MODE))
	lw	r2, (sp+F(IE))
	andi	r2, r2, 0x2
	bne	r1, r0, 1f

	/* to user mode, always with interrupts on */
	mvi	r2, 0x2
	mvhi	r3, hi(entry_state)
	ori	r3, r3, lo(entry_state)
	addi	r4, sp, FRAME_SIZE
	sw	(r3+ES_KSP), r4
1:
	wcsr	IE, r2			/* eret copies EIE to IE */
	lw	r1, (sp+F(R1))
	lw	r2, (sp+F(R2))
	lw	r3, (sp+F(R3))
	lw	r4, (sp+F(R4))
	lw	r5, (sp+F(R5))
	lw	r6, (sp+F(R6))
	lw	r7, (sp+F(R7))
	lw	r8, (sp+F(R8))
	lw	r9, (sp+F(R9))
	lw	r10, (sp+F(R10))
	lw	r11, (sp+F(R11))
	lw	r12, (sp+F(R12))
	lw	r13, (sp+F(R13))
	lw	r14, (sp+F(R14))
	lw	r15, (sp+F(R15))
	lw	r16, (sp+F(R16))
	lw	r17, (sp+F(R17))
	lw	r18, (sp+F(R18))
	lw	r19, (sp+F(R19))
	lw	r20, (sp+F(R20))
	lw	r21, (sp+F(R21))
	lw	r22, (sp+F(R22))
	lw	r23, (sp+F(R23))
	lw	r24, (sp+F(R24))
	lw	r25, (sp+F(R25))
	lw	gp, (sp+F(GP))
	lw	fp, (sp+F(FP))
	lw	ra, (sp+F(RA))
	lw	ea, (sp+F(EA))
	lw	ba, (sp+F(BA))
	lw	sp, (sp+F(SP))
	eret

	.text
/*
 * struct task_struct *__switch_to(struct task_struct *prev,
 *				   struct task_struct *next)
 *
 * Returns prev.  Interrupts are off.
 */
ENTRY(__switch_to)
	addi	sp, sp, -SF_SIZE
	sw	(sp+SF_R(11)), r11
	sw	(sp+SF_R(12)), r12
	sw	(sp+SF_R(13)), r13
	sw	(sp+SF_R(14)), r14
	sw	(sp+SF_R(15)), r15
	sw	(sp+SF_R(16)), r16
	sw	(sp+SF_R(17)), r17
	sw	(sp+SF_R(18)), r18
	sw	(sp+SF_R(19)), r19
	sw	(sp+SF_R(20)), r20
	sw	(sp+SF_R(21)), r21
	sw	(sp+SF_R(22)), r22
	sw	(sp+SF_R(23)), r23
	sw	(sp+SF_R(24)), r24
	sw	(sp+SF_R(25)), r25
	sw	(sp+SF_GP), gp
	sw	(sp+SF_FP), fp
	sw	(sp+SF_RA), ra

	mvi	r4, TASK_THREAD_KSP
	add	r3, r1, r4
	sw	(r3+0), sp
	add	r3, r2, r4
	lw	sp, (r3+0)

	mvhi	r3, hi(__current_task)
	ori	r3, r3, lo(__current_task)
	sw	(r3+0), r2

	lw	r11, (sp+SF_R(11))
	lw	r12, (sp+SF_R(12))
	lw	r13, (sp+SF_R(13))
	lw	r14, (sp+SF_R(14))
	lw	r15, (sp+SF_R(15))
	lw	r16, (sp+SF_R(16))
	lw	r17, (sp+SF_R(17))
	lw	r18, (sp+SF_R(18))
	lw	r19, (sp+SF_R(19))
	lw	r20, (sp+SF_R(20))
	lw	r21, (sp+SF_R(21))
	lw	r22, (sp+SF_R(22))
	lw	r23, (sp+SF_R(23))
	lw	r24, (sp+SF_R(24))
	lw	r25, (sp+SF_R(25))
	lw	gp, (sp+SF_GP)
	lw	fp, (sp+SF_FP)
	lw	ra, (sp+SF_RA)
	addi	sp, sp, SF_SIZE
	ret

/*
 * The first code of a new task, see copy_thread(): r1 is the previous task
 * from __switch_to, r11 the function of a kernel thread or 0 and r12 its
 * argument.  If the function returns, kernel_execve() has filled the frame
 * at sp for user mode.
 */
ENTRY(ret_from_fork)
	mv	r2, r11
	mv	r3, r12
	addi	r4, sp, 4
	calli	lm32_ret_from_fork
	bi	ret_from_exception
