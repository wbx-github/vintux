/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_H8300_LINKAGE_H
#define _ASM_H8300_LINKAGE_H

/*
 * ';' starts a comment in the assembler.  With the default ASM_NL the
 * .previous at the end of EXPORT_SYMBOL() would be lost, and the code of the
 * file would go to the .export_symbol section, which the linker discards.
 */
#define ASM_NL		!

#endif /* _ASM_H8300_LINKAGE_H */
