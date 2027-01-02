/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_SYSCALLS_H
#define _ASM_V850_SYSCALLS_H

#include <linux/linkage.h>

asmlinkage long sys_sigreturn(void);
#define sys_rt_sigreturn sys_rt_sigreturn
asmlinkage long sys_rt_sigreturn(void);

#include <asm-generic/syscalls.h>

#endif /* _ASM_V850_SYSCALLS_H */
