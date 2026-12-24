/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Mnemonics compatibility between the different versions of binutils
 */

#ifndef _ASM_KVX_ASM_COMPAT_H
#define _ASM_KVX_ASM_COMPAT_H

#ifdef __ASSEMBLER__

#ifdef CONFIG_AS_HAS_KVX_XCOPRO_INSNS
/* Load a TCA register without speculation on the cache content */
#define XLO_U	xlo.u
#else
#define XLO_U	lv
#define xso	sv
#define xmovetq	movetq
#define d1inval	dinval
#define i1inval	iinval
#endif

#endif /* __ASSEMBLER__ */

#endif /* _ASM_KVX_ASM_COMPAT_H */
