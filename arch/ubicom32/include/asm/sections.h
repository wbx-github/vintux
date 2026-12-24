/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_SECTIONS_H
#define _ASM_UBICOM32_SECTIONS_H

#include <linux/types.h>

extern char __ocm_text_run_begin[], __ocm_text_run_end[];
extern char __ocm_data_run_begin[], __ocm_data_run_end[];
extern char __ocm_free_begin[], __ocm_free_end[], __data_begin[];

#include <asm-generic/sections.h>

#endif /* _ASM_UBICOM32_SECTIONS_H */
