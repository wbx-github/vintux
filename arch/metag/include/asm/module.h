/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_METAG_MODULE_H
#define _ASM_METAG_MODULE_H

#include <asm-generic/module.h>

struct metag_plt_entry {
	/* Indirect jump instruction sequence. */
	unsigned long tramp[2];
};

struct mod_arch_specific {
	/* Indices of PLT sections within module. */
	unsigned int core_plt_section, init_plt_section;
};

#ifdef MODULE
/*
 * Calls only reach 1MB, so a big module needs its PLT to be in the middle.
 * Create one for each object and let the module loader pick the best one.
 */
asm(".section .plt." KBUILD_BASENAME ",\"ax\",@progbits; .balign 8; .previous");
asm(".section .init.plt,\"ax\",@progbits; .balign 8; .previous");
#endif

#endif /* _ASM_METAG_MODULE_H */
