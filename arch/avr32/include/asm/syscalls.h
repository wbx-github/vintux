/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * syscalls.h - Linux syscall interfaces (arch-specific)
 *
 * Copyright (c) 2008 Jaswinder Singh
 */
#ifndef _ASM_AVR32_SYSCALLS_H
#define _ASM_AVR32_SYSCALLS_H

#include <linux/compiler.h>
#include <linux/linkage.h>
#include <linux/types.h>

/* mm/cache.c */
asmlinkage long sys_cacheflush(int operation, void __user *addr, size_t len);

/* kernel/sys_avr32.c */
asmlinkage long sys_avr32_fallocate(int fd, int mode, u32 offset_hi,
				    u32 offset_lo, u32 len_hi, u32 len_lo);

/* kernel/signal.c */
asmlinkage long sys_rt_sigreturn(void);
#define sys_rt_sigreturn sys_rt_sigreturn

#include <asm-generic/syscalls.h>

#endif /* _ASM_AVR32_SYSCALLS_H */
