/* SPDX-License-Identifier: GPL-2.0 */
#include <linux/init.h>
#include <linux/linkage.h>
#include <asm/asm-offsets.h>
#include <asm/thread_info.h>

/*
 * The boot loader passes in
 *   r1  command line, or 0
 *   r2  start of the initrd, or 0
 *   r3  end of the initrd
 * The device tree is linked into the kernel.
 */
	__HEAD
ENTRY(_start)
	xor	r0, r0, r0		/* r0 is not hardwired to zero */
	wcsr	IE, r0			/* disable interrupts */
	wcsr	IM, r0

	/* the code may have been loaded by the CPU */
	nop
	nop
	nop
	nop
	wcsr	ICC, r0
	nop
	nop
	nop
	nop

	/* clear bss */
	mvhi	r10, hi(__bss_start)
	ori	r10, r10, lo(__bss_start)
	mvhi	r11, hi(__bss_stop)
	ori	r11, r11, lo(__bss_stop)
1:
	bgeu	r10, r11, 2f
	sw	(r10+0), r0
	addi	r10, r10, 4
	bi	1b
2:
	/* leave the room of task_pt_regs() at the top of the stack */
	mvhi	sp, hi(init_thread_union + THREAD_SIZE - PT_SIZE - 4)
	ori	sp, sp, lo(init_thread_union + THREAD_SIZE - PT_SIZE - 4)
	mvi	fp, 0			/* terminate the frame pointer */

	calli	lm32_start_kernel
3:	bi	3b
