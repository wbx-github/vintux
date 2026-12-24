/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_STRING_H
#define _ASM_UBICOM32_STRING_H

#define __HAVE_ARCH_MEMSET
extern void *memset(void *b, int c, size_t len);

#define __HAVE_ARCH_MEMCPY
extern void *memcpy(void *to, const void *from, size_t len);

#define __HAVE_ARCH_MEMMOVE
extern void *memmove(void *to, const void *from, size_t len);

#endif /* _ASM_UBICOM32_STRING_H */
