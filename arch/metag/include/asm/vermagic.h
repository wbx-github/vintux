/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_METAG_VERMAGIC_H
#define _ASM_METAG_VERMAGIC_H

#if defined CONFIG_METAG_META12
#define MODULE_ARCH_VERMAGIC "META 1.2 "
#elif defined CONFIG_METAG_META21
#define MODULE_ARCH_VERMAGIC "META 2.1 "
#else
#define MODULE_ARCH_VERMAGIC ""
#endif

#endif /* _ASM_METAG_VERMAGIC_H */
