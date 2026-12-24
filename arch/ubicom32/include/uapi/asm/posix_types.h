/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef _UAPI_ASM_UBICOM32_POSIX_TYPES_H
#define _UAPI_ASM_UBICOM32_POSIX_TYPES_H

/*
 * uClibc has its own copy of these types in <bits/kernel_types.h>.  It uses the
 * include guard of the older kernel headers to make sure that only one of them
 * is used.  Add the types that it doesn't know.
 */
#ifdef __ARCH_UBICOM32_POSIX_TYPES_H

typedef long		__kernel_old_time_t;
typedef long long	__kernel_time64_t;
typedef int		__kernel_timer_t;
typedef int		__kernel_clockid_t;

#else
#define __ARCH_UBICOM32_POSIX_TYPES_H

typedef unsigned short	__kernel_mode_t;
#define __kernel_mode_t __kernel_mode_t

/* the compiler uses long for these types */
typedef unsigned long	__kernel_size_t;
typedef long		__kernel_ssize_t;
typedef long		__kernel_ptrdiff_t;
#define __kernel_size_t __kernel_size_t

typedef unsigned short	__kernel_ipc_pid_t;
#define __kernel_ipc_pid_t __kernel_ipc_pid_t

typedef unsigned short	__kernel_uid_t;
typedef unsigned short	__kernel_gid_t;
#define __kernel_uid_t __kernel_uid_t

typedef unsigned short	__kernel_old_dev_t;
#define __kernel_old_dev_t __kernel_old_dev_t

#include <asm-generic/posix_types.h>

#endif /* __ARCH_UBICOM32_POSIX_TYPES_H */

#endif
