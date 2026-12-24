/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_MMU_H
#define _ASM_UBICOM32_MMU_H

typedef struct {
	unsigned long asid;
	long rollover;
#ifdef CONFIG_BINFMT_ELF_FDPIC
	unsigned long exec_fdpic_loadmap;
	unsigned long interp_fdpic_loadmap;
#endif
} mm_context_t;

#endif /* _ASM_UBICOM32_MMU_H */
