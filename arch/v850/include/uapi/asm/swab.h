/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef _UAPI_ASM_V850_SWAB_H
#define _UAPI_ASM_V850_SWAB_H

#include <linux/types.h>
#include <linux/compiler.h>

static __inline__ __attribute_const__ __u32 __arch_swab32(__u32 word)
{
	__u32 res;

	__asm__ ("bsw %1, %0" : "=r" (res) : "r" (word) : "cc");
	return res;
}
#define __arch_swab32 __arch_swab32

static __inline__ __attribute_const__ __u16 __arch_swab16(__u16 half)
{
	__u32 res;

	__asm__ ("bsh %1, %0" : "=r" (res) : "r" (half) : "cc");
	return res;
}
#define __arch_swab16 __arch_swab16

#define __SWAB_64_THRU_32__

#endif /* _UAPI_ASM_V850_SWAB_H */
