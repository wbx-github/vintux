/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_UACCESS_H
#define _ASM_V850_UACCESS_H

#include <asm/page.h>

/*
 * There is no MMU that could catch a bad pointer, but user space can only
 * have valid data in the main memory. This makes system calls return EFAULT
 * for a NULL pointer at least, and protects the interrupt vectors.
 */
/* limits strncpy_from_user() and strnlen_user() to what __access_ok() allows */
#define TASK_SIZE_MAX	memory_end

#define __access_ok __access_ok
static inline bool __access_ok(const void __user *ptr, unsigned long size)
{
	unsigned long addr = (unsigned long)ptr;

	return !size || (addr >= memory_start && addr < memory_end &&
			 size <= memory_end - addr);
}

#include <asm-generic/uaccess.h>

#endif /* _ASM_V850_UACCESS_H */
