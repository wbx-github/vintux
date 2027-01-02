/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
/*
 * uClibc has its own version of these types, and uses the same include guard
 * (without _UAPI, that is removed by headers_install).
 */
#ifndef _UAPI__V850_POSIX_TYPES_H__
#define _UAPI__V850_POSIX_TYPES_H__

typedef unsigned short	__kernel_ipc_pid_t;
#define __kernel_ipc_pid_t __kernel_ipc_pid_t

#include <asm-generic/posix_types.h>

#endif /* _UAPI__V850_POSIX_TYPES_H__ */
