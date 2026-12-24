/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_LM32_SYSCALLS_H
#define _ASM_LM32_SYSCALLS_H

#include <linux/compiler.h>
#include <linux/linkage.h>

asmlinkage long sys_lm32_clone(unsigned long fn, unsigned long newsp,
			       unsigned long clone_flags, unsigned long arg,
			       int __user *parent_tidptr,
			       int __user *child_tidptr);

#define sys_rt_sigreturn sys_rt_sigreturn
asmlinkage long sys_rt_sigreturn(void);

#include <asm-generic/syscalls.h>

#endif /* _ASM_LM32_SYSCALLS_H */
