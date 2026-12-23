/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_CRIS_LINKAGE_H
#define _ASM_CRIS_LINKAGE_H

/* ';' starts a comment, '@' separates statements */
#define ASM_NL		@

/* instructions are 2 byte aligned, and there is nothing to gain from more */
#define __ALIGN		.balign 4
#define __ALIGN_STR	".balign 4"

#endif /* _ASM_CRIS_LINKAGE_H */
