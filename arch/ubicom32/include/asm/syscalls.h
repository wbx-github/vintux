/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_SYSCALLS_H
#define _ASM_UBICOM32_SYSCALLS_H

asmlinkage long sys_mmap2(unsigned long addr, unsigned long len,
			  unsigned long prot, unsigned long flags,
			  unsigned long fd, unsigned long pgoff);
asmlinkage long sys_cacheflush(unsigned long addr, int scope, int cache,
			       unsigned long len);
asmlinkage long sys_getpagesize(void);
asmlinkage long sys_ubicom32_vfork(void);

#include <asm-generic/syscalls.h>

#endif /* _ASM_UBICOM32_SYSCALLS_H */
