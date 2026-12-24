// SPDX-License-Identifier: GPL-2.0
#include <linux/syscalls.h>
#include <linux/unistd.h>

#include <asm/syscall.h>
#include <asm/syscalls.h>

/*
 * The arguments follow the C library's
 *   int clone(int (*fn)(void *arg), void *child_stack, int flags, void *arg,
 *             pid_t *ptid, void *tls, pid_t *ctid);
 * to avoid reshuffling the registers there.  The kernel ignores fn and arg;
 * ctid is in the sixth register instead of tls, which lm32 has no use for.
 */
asmlinkage long sys_lm32_clone(unsigned long fn, unsigned long newsp,
			       unsigned long clone_flags, unsigned long arg,
			       int __user *parent_tidptr,
			       int __user *child_tidptr)
{
	struct kernel_clone_args args = {
		.flags		= lower_32_bits(clone_flags) & ~CSIGNAL,
		.pidfd		= parent_tidptr,
		.child_tid	= child_tidptr,
		.parent_tid	= parent_tidptr,
		.exit_signal	= lower_32_bits(clone_flags) & CSIGNAL,
		.stack		= newsp,
	};

	return kernel_clone(&args);
}

#define sys_clone	sys_lm32_clone
#define sys_mmap2	sys_mmap_pgoff

#define __SYSCALL(nr, call)	[nr] = (call),
#define __SYSCALL_WITH_COMPAT(nr, native, compat)	__SYSCALL(nr, native)

void * const sys_call_table[__NR_syscalls] = {
	[0 ... __NR_syscalls - 1] = sys_ni_syscall,
#include <asm/syscall_table_32.h>
};
