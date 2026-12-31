/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __ASM_AVR32_MMU_H
#define __ASM_AVR32_MMU_H

/* Default "unsigned long" context */
typedef unsigned long mm_context_t;

/* one unified TLB, the number of entries is in the CONFIG1 register */
#define MMU_DTLB_ENTRIES	32

#endif /* __ASM_AVR32_MMU_H */
