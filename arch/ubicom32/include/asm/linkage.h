/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_LINKAGE_H
#define _ASM_UBICOM32_LINKAGE_H

#define __ALIGN		.align 4
#define __ALIGN_STR	".align 4"

/* code and data in the on-chip memory */
#define __ocm_text	__attribute__((__section__(".ocm_text")))
#define __ocm_data	__attribute__((__section__(".ocm_data")))

#endif /* _ASM_UBICOM32_LINKAGE_H */
