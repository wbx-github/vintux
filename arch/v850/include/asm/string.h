/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_STRING_H
#define _ASM_V850_STRING_H

#ifdef __KERNEL__

#include <linux/types.h>

#define __HAVE_ARCH_MEMCPY
extern void *memcpy(void *dst, const void *src, size_t size);

#define __HAVE_ARCH_MEMMOVE
extern void *memmove(void *dst, const void *src, size_t size);

#define __HAVE_ARCH_MEMSET
extern void *memset(void *dst, int val, size_t count);

#endif /* __KERNEL__ */

#endif /* _ASM_V850_STRING_H */
