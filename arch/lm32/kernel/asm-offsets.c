// SPDX-License-Identifier: GPL-2.0
#define COMPILE_OFFSETS

#include <linux/kbuild.h>
#include <linux/sched.h>

#include <asm/ptrace.h>

int main(void)
{
	OFFSET(TASK_THREAD_KSP, task_struct, thread.ksp);

	DEFINE(PT_SIZE, sizeof(struct pt_regs));
	OFFSET(PT_R0, pt_regs, r0);
	OFFSET(PT_R1, pt_regs, r1);
	OFFSET(PT_R2, pt_regs, r2);
	OFFSET(PT_R3, pt_regs, r3);
	OFFSET(PT_R4, pt_regs, r4);
	OFFSET(PT_R5, pt_regs, r5);
	OFFSET(PT_R6, pt_regs, r6);
	OFFSET(PT_R7, pt_regs, r7);
	OFFSET(PT_R8, pt_regs, r8);
	OFFSET(PT_R9, pt_regs, r9);
	OFFSET(PT_R10, pt_regs, r10);
	OFFSET(PT_R11, pt_regs, r11);
	OFFSET(PT_R12, pt_regs, r12);
	OFFSET(PT_R13, pt_regs, r13);
	OFFSET(PT_R14, pt_regs, r14);
	OFFSET(PT_R15, pt_regs, r15);
	OFFSET(PT_R16, pt_regs, r16);
	OFFSET(PT_R17, pt_regs, r17);
	OFFSET(PT_R18, pt_regs, r18);
	OFFSET(PT_R19, pt_regs, r19);
	OFFSET(PT_R20, pt_regs, r20);
	OFFSET(PT_R21, pt_regs, r21);
	OFFSET(PT_R22, pt_regs, r22);
	OFFSET(PT_R23, pt_regs, r23);
	OFFSET(PT_R24, pt_regs, r24);
	OFFSET(PT_R25, pt_regs, r25);
	OFFSET(PT_GP, pt_regs, gp);
	OFFSET(PT_FP, pt_regs, fp);
	OFFSET(PT_SP, pt_regs, sp);
	OFFSET(PT_RA, pt_regs, ra);
	OFFSET(PT_EA, pt_regs, ea);
	OFFSET(PT_BA, pt_regs, ba);
	OFFSET(PT_MODE, pt_regs, pt_mode);
	OFFSET(PT_IE, pt_regs, ie);
	OFFSET(PT_SYSCALLNO, pt_regs, syscallno);

	return 0;
}
