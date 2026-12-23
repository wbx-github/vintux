/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_H8300_SYSCALLS_H
#define _ASM_H8300_SYSCALLS_H

#include <linux/compiler.h>
#include <linux/linkage.h>

/* the arguments are in memory: there are more than the registers can hold */
asmlinkage long sys_h8300_clone(unsigned long __user *args);
asmlinkage long sys_h8300_fallocate(int fd, int mode,
				    unsigned long off_hi, unsigned long off_lo,
				    unsigned long len_hi, unsigned long len_lo);

#define sys_rt_sigreturn sys_rt_sigreturn
asmlinkage long sys_rt_sigreturn(void);

#include <asm-generic/syscalls.h>

#endif /* _ASM_H8300_SYSCALLS_H */
