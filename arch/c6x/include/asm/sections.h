/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_C6X_SECTIONS_H
#define _ASM_C6X_SECTIONS_H

#include <asm-generic/sections.h>

extern char _vectors_start[];
extern char _vectors_end[];

extern char _data_lma[];

extern char _uboot_bootargs[];

#endif /* _ASM_C6X_SECTIONS_H */
