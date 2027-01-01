/* SPDX-License-Identifier: GPL-2.0 */
#include <uapi/asm/unistd.h>

#define __ARCH_WANT_RENAMEAT
#define __ARCH_WANT_STAT64
#define __ARCH_WANT_SET_GET_RLIMIT
#define __ARCH_WANT_SYS_CLONE
#define __ARCH_WANT_TIME32_SYSCALLS

#define NR_syscalls	__NR_syscalls
