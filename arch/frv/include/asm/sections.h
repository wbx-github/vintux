/* SPDX-License-Identifier: GPL-2.0-or-later */
/* sections.h: linkage layout variables
 *
 * Copyright (C) 2004 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */

#ifndef _ASM_SECTIONS_H
#define _ASM_SECTIONS_H

#ifndef __ASSEMBLER__

#include <linux/types.h>
#include <asm-generic/sections.h>

/*
 * we don't want to put variables in the GP-REL section if they're not used very much - that would
 * be waste since GP-REL addressing is limited to GP16+/-2048
 */
#define __nongpreldata	__attribute__((section(".data")))
#define __nongprelbss	__attribute__((section(".bss")))

/*
 * linker symbols
 */
extern char __kernel_image_start[], __kernel_image_end[];

extern unsigned long __nongprelbss memory_start;
extern unsigned long __nongprelbss memory_end;

#endif
#endif /* _ASM_SECTIONS_H */
