/*
 * Copyright 2004-2009 Analog Devices Inc.
 *
 * Licensed under the GPL-2 or later.
 *
 * Based on: include/asm-m68knommu/uaccess.h
 */

#ifndef __BLACKFIN_UACCESS_H
#define __BLACKFIN_UACCESS_H

/*
 * User space memory access functions
 */
#include <linux/string.h>
#include <linux/unaligned.h>

#include <asm/blackfin.h>
#include <asm/sections.h>

/*
 * There is no MMU that catches a bad access of the kernel, so everything has
 * to be checked in advance.
 */
#ifdef CONFIG_ACCESS_CHECK
extern int _access_ok(unsigned long addr, unsigned long size);
#define __access_ok(addr, size)	_access_ok((unsigned long)(addr), (size))
#endif

/*
 * The CPU takes an exception for a misaligned access.  That is fine if it
 * happens in userspace, but in the kernel it is fatal.
 */
static __always_inline int
__get_user_fn(size_t size, const void __user *from, void *to)
{
	unsigned long addr = (__force unsigned long)from;

	switch (size) {
	case 1:
		*(u8 *)to = *(volatile u8 __force *)from;
		break;
	case 2:
		if (likely(!(addr & 1)))
			*(u16 *)to = *(volatile u16 __force *)from;
		else
			*(u16 *)to = get_unaligned((u16 __force *)from);
		break;
	case 4:
		if (likely(!(addr & 3)))
			*(u32 *)to = *(volatile u32 __force *)from;
		else
			*(u32 *)to = get_unaligned((u32 __force *)from);
		break;
	default:
		memcpy(to, (const void __force *)from, size);
		break;
	}

	return 0;
}
#define __get_user_fn(sz, u, k)	__get_user_fn(sz, u, k)

static __always_inline int
__put_user_fn(size_t size, void __user *to, void *from)
{
	unsigned long addr = (__force unsigned long)to;

	switch (size) {
	case 1:
		*(volatile u8 __force *)to = *(u8 *)from;
		break;
	case 2:
		if (likely(!(addr & 1)))
			*(volatile u16 __force *)to = *(u16 *)from;
		else
			put_unaligned(*(u16 *)from, (u16 __force *)to);
		break;
	case 4:
		if (likely(!(addr & 3)))
			*(volatile u32 __force *)to = *(u32 *)from;
		else
			put_unaligned(*(u32 *)from, (u32 __force *)to);
		break;
	default:
		memcpy((void __force *)to, from, size);
		break;
	}

	return 0;
}
#define __put_user_fn(sz, u, k)	__put_user_fn(sz, u, k)

static inline unsigned long __must_check
raw_copy_from_user(void *to, const void __user *from, unsigned long n)
{
	memcpy(to, (const void __force *)from, n);
	return 0;
}

static inline unsigned long __must_check
raw_copy_to_user(void __user *to, const void *from, unsigned long n)
{
	memcpy((void __force *)to, from, n);
	SSYNC();
	return 0;
}

#define INLINE_COPY_FROM_USER
#define INLINE_COPY_TO_USER

/* Safe access to any address, see mm/maccess.c */
extern long bfin_kernel_read_nofault(void *dst, const void *src, size_t size);
extern long bfin_kernel_write_nofault(void *dst, const void *src, size_t size);

#define __get_kernel_nofault(dst, src, type, err_label)			\
do {									\
	if (bfin_kernel_read_nofault(dst, src, sizeof(type)))		\
		goto err_label;						\
} while (0)

#define __put_kernel_nofault(dst, src, type, err_label)			\
do {									\
	if (bfin_kernel_write_nofault(dst, src, sizeof(type)))		\
		goto err_label;						\
} while (0)

#include <asm-generic/uaccess.h>

/* How to interpret these return values:
 *	CORE:      can be accessed by core load or dma memcpy
 *	CORE_ONLY: can only be accessed by core load
 *	DMA:       can only be accessed by dma memcpy
 *	IDMA:      can only be accessed by interprocessor dma memcpy (BF561)
 *	ITEST:     can be accessed by isram memcpy or dma memcpy
 */
enum {
	BFIN_MEM_ACCESS_CORE = 0,
	BFIN_MEM_ACCESS_CORE_ONLY,
	BFIN_MEM_ACCESS_DMA,
	BFIN_MEM_ACCESS_IDMA,
	BFIN_MEM_ACCESS_ITEST,
};
/**
 *	bfin_mem_access_type() - what kind of memory access is required
 *	@addr:   the address to check
 *	@size:   number of bytes needed
 *	@return: <0 is error, >=0 is BFIN_MEM_ACCESS_xxx enum (see above)
 */
int bfin_mem_access_type(unsigned long addr, unsigned long size);

#endif				/* _BLACKFIN_UACCESS_H */
