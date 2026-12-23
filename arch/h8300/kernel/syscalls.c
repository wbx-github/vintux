// SPDX-License-Identifier: GPL-2.0
#include <linux/syscalls.h>
#include <linux/signal.h>
#include <linux/unistd.h>

#include <asm/syscalls.h>
#include <asm/traps.h>

#define sys_clone sys_h8300_clone
#define sys_mmap2 sys_mmap_pgoff

/*
 * gcc passes a long long in two registers only while two are left, and
 * spills it to the stack otherwise.  For fallocate(int, int, loff_t,
 * loff_t) that puts both offsets on the stack, where the syscall entry
 * has er4, er5, er6 and then er3 -- not the order the C library hands
 * the six 32-bit halves over in.  Take them as halves, high word first.
 */
asmlinkage long sys_h8300_fallocate(int fd, int mode,
				    unsigned long off_hi, unsigned long off_lo,
				    unsigned long len_hi, unsigned long len_lo)
{
	return sys_fallocate(fd, mode, ((loff_t)off_hi << 32) | off_lo,
			     ((loff_t)len_hi << 32) | len_lo);
}
#define sys_fallocate sys_h8300_fallocate

#define __SYSCALL(nr, call) [nr] = (call),
#define __SYSCALL_WITH_COMPAT(nr, native, compat) __SYSCALL(nr, native)

void * const _sys_call_table[__NR_syscalls] = {
	[0 ... __NR_syscalls - 1] = sys_ni_syscall,
#include <asm/syscall_table_32.h>
};
