/* SPDX-License-Identifier: GPL-2.0 */
/* room for the veneers of far calls, see arch/lm32/kernel/module.c */
SECTIONS {
	.plt : { BYTE(0) }
}
