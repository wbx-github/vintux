/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2004-2006 Atmel Corporation
 */

#include <linux/export.h>
#include <linux/linkage.h>
#include <asm/page.h>

/*
 * clear_page
 * r12: P1 address (to)
 */
	.text
	.global clear_page
clear_page:
	sub	r9, r12, -PAGE_SIZE
	mov     r10, 0
	mov	r11, 0
0:      st.d    r12++, r10
	cp      r12, r9
	brne	0b
	mov     pc, lr
EXPORT_SYMBOL(clear_page)
