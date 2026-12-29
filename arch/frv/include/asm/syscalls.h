/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_SYSCALLS_H
#define _ASM_SYSCALLS_H

#include <linux/linkage.h>

/* arch/frv/kernel/signal.c */
asmlinkage int sys_sigreturn(void);
asmlinkage int sys_rt_sigreturn(void);

/* arch/frv/kernel/sys_frv.c */
asmlinkage long sys_mmap2(unsigned long addr, unsigned long len,
			  unsigned long prot, unsigned long flags,
			  unsigned long fd, unsigned long pgoff);

#endif /* _ASM_SYSCALLS_H */
