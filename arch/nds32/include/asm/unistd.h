/* SPDX-License-Identifier: GPL-2.0 */

#ifndef _ASM_NDS32_UNISTD_H
#define _ASM_NDS32_UNISTD_H

#include <uapi/asm/unistd.h>

#define __ARCH_WANT_STAT64
#define __ARCH_WANT_SYS_CLONE

#define NR_syscalls (__NR_syscalls)

#endif /* _ASM_NDS32_UNISTD_H */
