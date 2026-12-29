/* SPDX-License-Identifier: GPL-2.0-or-later */
/* string.h: FRV string handling
 *
 * Copyright (C) 2003 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */
#ifndef _ASM_STRING_H_
#define _ASM_STRING_H_

#define __HAVE_ARCH_MEMSET 1
#define __HAVE_ARCH_MEMCPY 1

extern void *memset(void *, int, __kernel_size_t);
extern void *memcpy(void *, const void *, __kernel_size_t);

#endif /* _ASM_STRING_H_ */
