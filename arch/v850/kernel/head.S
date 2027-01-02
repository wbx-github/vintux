/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Lowest-level startup code
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#include <linux/init.h>
#include <linux/linkage.h>
#include <asm/asm-offsets.h>
#include <asm/entry.h>
#include <asm/thread_info.h>

	__HEAD
SYM_CODE_START(_start)
	// Make sure interrupts are turned off, just in case
	di

	// Zero bss area, since we can't rely upon any loader to do so
	mov	hilo(__bss_start), r6
	mov	hilo(__bss_stop), r7
1:	st.w	r0, 0[r6]
	add	4, r6
	cmp	r7, r6
	bl	1b

	// The initial thread's stack, and the current task pointer
	mov	hilo(init_stack + THREAD_SIZE), sp
	st.w	sp, KSP_DISP[r0]
	mov	hilo(init_task), r16
	st.w	r16, CURRENT_DISP[r0]

	// We're in kernel mode
	mov	1, r19
	st.w	r19, KM_DISP[r0]

	mov	hilo(start_kernel), r12
	jmp	[r12]
SYM_CODE_END(_start)
