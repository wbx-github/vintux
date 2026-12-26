/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Head of a flat kernel image for loaders, which only know the load address.
 *
 * uCbootloader takes the entry point from the second word of the image. A
 * loader which simply jumps to the start of the image works as well. R0 is
 * the pointer to the command line and has to be preserved.
 */

#include <linux/linkage.h>

	.section .head.text.trampoline, "ax"
	jump.s 1f;
	nop;
	.long __start;
1:
	p0.l = __start;
	p0.h = __start;
	jump (p0);
