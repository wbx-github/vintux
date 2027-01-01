// SPDX-License-Identifier: GPL-2.0-only
/*
 *  Port on Texas Instruments TMS320C6x architecture
 *
 *  Copyright (C) 2004, 2009, 2010, 2011 Texas Instruments Incorporated
 *  Author: Aurelien Jacquiot (aurelien.jacquiot@jaluna.com)
 */
#include <linux/module.h>
#include <linux/syscalls.h>
#include <linux/uaccess.h>

#include <asm/syscalls.h>

/* sys_cache_sync -- sync caches over given range */
asmlinkage int sys_cache_sync(unsigned long s, unsigned long e)
{
	L1D_cache_block_writeback_invalidate(s, e);
	L1P_cache_block_invalidate(s, e);

	return 0;
}

/* Provide the actual syscall number to call mapping. */
#undef __SYSCALL
#define __SYSCALL(nr, call) [nr] = (call),
#define __SYSCALL_WITH_COMPAT(nr, native, compat) __SYSCALL(nr, native)

/*
 * User space passes each half of a 64-bit argument in its own register, in
 * memory order.
 */
#ifdef CONFIG_CPU_BIG_ENDIAN
#define ARG64(a, b)	(((u64)(a) << 32) | (b))
#else
#define ARG64(a, b)	(((u64)(b) << 32) | (a))
#endif

asmlinkage long sys_readahead_c6x(int fd, u32 off_a, u32 off_b, size_t count)
{
	return ksys_readahead(fd, ARG64(off_a, off_b), count);
}

asmlinkage long sys_sync_file_range_c6x(int fd, u32 off_a, u32 off_b,
					u32 len_a, u32 len_b,
					unsigned int flags)
{
	return ksys_sync_file_range(fd, ARG64(off_a, off_b),
				    ARG64(len_a, len_b), flags);
}

/*
 * Use trampolines
 */
#define sys_pread64		sys_pread_c6x
#define sys_pwrite64		sys_pwrite_c6x
#define sys_truncate64		sys_truncate64_c6x
#define sys_ftruncate64		sys_ftruncate64_c6x
#define sys_fadvise64_64	sys_fadvise64_64_c6x
#define sys_fallocate		sys_fallocate_c6x
#define sys_readahead		sys_readahead_c6x
#define sys_sync_file_range	sys_sync_file_range_c6x

/* Use sys_mmap_pgoff directly */
#define sys_mmap2 sys_mmap_pgoff

void *sys_call_table[__NR_syscalls] = {
	[0 ... __NR_syscalls - 1] = sys_ni_syscall,
#include <asm/syscall_table_32.h>
};
