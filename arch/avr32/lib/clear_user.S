/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright 2004-2006 Atmel Corporation
 */
#include <linux/export.h>
#include <asm/asm.h>

	.text
	.align	1
	.global	__clear_user
	.type	__clear_user, "function"
__clear_user:
	mov	r9, r12
	mov	r8, 0
	andl	r9, 3, COH
	brne	5f

1:	sub	r11, 4
	brlt	2f

10:	st.w	r12++, r8
	sub	r11, 4
	brge	10b

2:	sub	r11, -4
	reteq	0

	/* Unaligned count or address */
	bld	r11, 1
	brcc	12f
11:	st.h	r12++, r8
	sub	r11, 2
	reteq	0
12:	st.b	r12++, r8
	retal	0

	/* Unaligned address */
5:	cp.w	r11, 4
	brlt	2b

	lsl	r9, 2
	add	pc, pc, r9
13:	st.b	r12++, r8
	sub	r11, 1
14:	st.b	r12++, r8
	sub	r11, 1
15:	st.b	r12++, r8
	sub	r11, 1
	rjmp	1b

	.size	__clear_user, . - __clear_user
EXPORT_SYMBOL(__clear_user)

	.section .fixup, "ax"
	.align	1
18:	sub	r11, -4
19:	retal	r11

	.section __ex_table, "a"
	.align	2
	.long	10b, 18b
	.long	11b, 19b
	.long	12b, 19b
	.long	13b, 19b
	.long	14b, 19b
	.long	15b, 19b
