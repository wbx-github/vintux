/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
/*
 * (C) Copyright 2007
 *     Theobroma Systems <www.theobroma-systems.com>
 */
#ifndef _UAPI_ASM_LM32_PT_REGS_H
#define _UAPI_ASM_LM32_PT_REGS_H

#define PT_MODE_KERNEL 1
#define PT_MODE_USER   0

#ifndef __ASSEMBLY__

typedef unsigned long lm32_reg_t;

/*
 * The registers as user space sees them: in the signal frame and with
 * PTRACE_GETREGS and PTRACE_GETREGSET.  ea is the program counter.
 */
struct user_pt_regs {
	lm32_reg_t r0;
	lm32_reg_t r1;
	lm32_reg_t r2;
	lm32_reg_t r3;
	lm32_reg_t r4;
	lm32_reg_t r5;
	lm32_reg_t r6;
	lm32_reg_t r7;
	lm32_reg_t r8;
	lm32_reg_t r9;
	lm32_reg_t r10;
	lm32_reg_t r11;
	lm32_reg_t r12;
	lm32_reg_t r13;
	lm32_reg_t r14;
	lm32_reg_t r15;
	lm32_reg_t r16;
	lm32_reg_t r17;
	lm32_reg_t r18;
	lm32_reg_t r19;
	lm32_reg_t r20;
	lm32_reg_t r21;
	lm32_reg_t r22;
	lm32_reg_t r23;
	lm32_reg_t r24;
	lm32_reg_t r25;
	lm32_reg_t gp;
	lm32_reg_t fp;
	lm32_reg_t sp;
	lm32_reg_t ra;
	lm32_reg_t ea;
	lm32_reg_t ba;
	unsigned int pt_mode;
};

#ifndef __KERNEL__
/* the name that user space knows; the kernel's own pt_regs is longer */
#define pt_regs user_pt_regs
#endif

#endif /* !__ASSEMBLY__ */

#endif /* _UAPI_ASM_LM32_PT_REGS_H */
