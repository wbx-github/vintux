/* SPDX-License-Identifier: GPL-2.0-or-later */
/* mmu.h: memory management context for FR-V
 *
 * Copyright (C) 2004 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */
#ifndef _ASM_MMU_H
#define _ASM_MMU_H

typedef struct {
	unsigned long		end_brk;

#ifdef CONFIG_BINFMT_ELF_FDPIC
	unsigned long		exec_fdpic_loadmap;
	unsigned long		interp_fdpic_loadmap;
#endif
} mm_context_t;

#endif /* _ASM_MMU_H */
