/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_LM32_MODULE_H
#define _ASM_LM32_MODULE_H

#include <asm-generic/module.h>

struct mod_arch_specific {
	unsigned int plt_shndx;		/* index of the .plt section */
	unsigned int plt_max;		/* number of entries in it */
};

#endif /* _ASM_LM32_MODULE_H */
