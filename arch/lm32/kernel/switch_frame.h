/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LM32_KERNEL_SWITCH_FRAME_H
#define _LM32_KERNEL_SWITCH_FRAME_H

/*
 * What __switch_to() keeps on the kernel stack of a task that does not run:
 * the call saved registers, at sp + 4 as sp points to a free word.
 */
#define SF_R(n)		(4 + ((n) - 11) * 4)	/* r11 ... r25 */
#define SF_GP		(4 + 15 * 4)
#define SF_FP		(4 + 16 * 4)
#define SF_RA		(4 + 17 * 4)
#define SF_SIZE		(18 * 4)

#ifndef __ASSEMBLER__
struct switch_frame {
	unsigned long r11, r12, r13, r14, r15, r16, r17, r18, r19, r20;
	unsigned long r21, r22, r23, r24, r25, gp, fp, ra;
};
#endif

#endif
