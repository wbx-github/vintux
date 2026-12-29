/* SPDX-License-Identifier: GPL-2.0-or-later */
/* uaccess.h: userspace accessor functions
 *
 * Copyright (C) 2004 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */
#ifndef _ASM_UACCESS_H
#define _ASM_UACCESS_H

#include <asm/sections.h>

/*
 * Userspace lives in the same SDRAM as the kernel.  There is nothing to fix
 * up a bad access, so make sure that at least there is memory.
 */
static inline int __access_ok(const void __user *ptr, unsigned long size)
{
	unsigned long addr = (unsigned long) ptr;

	return addr >= memory_start && addr <= memory_end &&
		size <= memory_end - addr;
}
#define __access_ok __access_ok

/* strncpy_from_user() and strnlen_user() check up to here */
#define TASK_SIZE_MAX	memory_end

#include <asm-generic/uaccess.h>

#endif /* _ASM_UACCESS_H */
