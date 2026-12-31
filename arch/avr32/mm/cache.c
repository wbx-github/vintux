// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2004-2006 Atmel Corporation
 */

#include <linux/capability.h>
#include <linux/export.h>
#include <linux/mm.h>
#include <linux/sched/signal.h>
#include <linux/syscalls.h>

#include <asm/cacheflush.h>
#include <asm/cachectl.h>
#include <asm/processor.h>
#include <linux/uaccess.h>
#include <asm/syscalls.h>

/*
 * If you attempt to flush anything more than this, you need superuser
 * privileges.  The value is completely arbitrary.
 */
#define CACHEFLUSH_MAX_LEN	1024

void invalidate_dcache_region(void *start, size_t size)
{
	unsigned long v, begin, end, linesz, mask;

	linesz = boot_cpu_data.dcache.linesz;
	mask = linesz - 1;

	/* when first and/or last cachelines are shared, flush them
	 * instead of invalidating ... never discard valid data!
	 */
	begin = (unsigned long)start;
	end = begin + size;

	if (begin & mask) {
		flush_dcache_line(start);
		begin += linesz;
	}
	if (end & mask) {
		flush_dcache_line((void *)end);
		end &= ~mask;
	}

	/* remaining cachelines only need invalidation */
	for (v = begin; v < end; v += linesz)
		invalidate_dcache_line((void *)v);
	flush_write_buffer();
}

void clean_dcache_region(void *start, size_t size)
{
	unsigned long v, begin, end, linesz;

	linesz = boot_cpu_data.dcache.linesz;
	begin = (unsigned long)start & ~(linesz - 1);
	end = ((unsigned long)start + size + linesz - 1) & ~(linesz - 1);

	for (v = begin; v < end; v += linesz)
		clean_dcache_line((void *)v);
	flush_write_buffer();
}

void flush_dcache_region(void *start, size_t size)
{
	unsigned long v, begin, end, linesz;

	linesz = boot_cpu_data.dcache.linesz;
	begin = (unsigned long)start & ~(linesz - 1);
	end = ((unsigned long)start + size + linesz - 1) & ~(linesz - 1);

	for (v = begin; v < end; v += linesz)
		flush_dcache_line((void *)v);
	flush_write_buffer();
}

void invalidate_icache_region(void *start, size_t size)
{
	unsigned long v, begin, end, linesz;

	linesz = boot_cpu_data.icache.linesz;
	begin = (unsigned long)start & ~(linesz - 1);
	end = ((unsigned long)start + size + linesz - 1) & ~(linesz - 1);

	for (v = begin; v < end; v += linesz)
		invalidate_icache_line((void *)v);
}

static inline void __flush_icache_range(unsigned long start, unsigned long end)
{
	unsigned long v, linesz;

	linesz = boot_cpu_data.dcache.linesz;
	for (v = start; v < end; v += linesz) {
		clean_dcache_line((void *)v);
		invalidate_icache_line((void *)v);
	}

	flush_write_buffer();
}

/*
 * This one is called after a module has been loaded.
 */
void flush_icache_range(unsigned long start, unsigned long end)
{
	unsigned long linesz;

	linesz = boot_cpu_data.dcache.linesz;
	__flush_icache_range(start & ~(linesz - 1),
			     (end + linesz - 1) & ~(linesz - 1));
}
EXPORT_SYMBOL(flush_icache_range);

/*
 * This one is called when pages are mapped into the address space of a user.
 */
void flush_icache_pages(struct vm_area_struct *vma, struct page *page,
			unsigned int nr)
{
	if (vma->vm_flags & VM_EXEC) {
		unsigned long v = (unsigned long)page_address(page);

		__flush_icache_range(v, v + nr * PAGE_SIZE);
	}
}

/*
 * The range is only checked to be in the user part of the address space, not
 * that something is mapped there.
 */
static int flush_icache_user_line(unsigned long addr)
{
	int err = 0;

	asm volatile("1:	cache	%1[0], %2\n"
		     "2:	cache	%1[0], %3\n"
		     "3:\n"
		     "	.subsection 1\n"
		     "4:	mov	%0, %4\n"
		     "	rjmp	3b\n"
		     "	.subsection 0\n"
		     "	.section __ex_table, \"a\"\n"
		     "	.long	1b, 4b\n"
		     "	.long	2b, 4b\n"
		     "	.previous\n"
		     : "+r"(err)
		     : "r"(addr), "n"(CACHE_OP_DCACHE_CLEAN),
		       "n"(CACHE_OP_ICACHE_INVALIDATE), "i"(-EFAULT)
		     : "memory");
	return err;
}

SYSCALL_DEFINE3(cacheflush, int, operation, void __user *, addr, size_t, len)
{
	unsigned long linesz = boot_cpu_data.dcache.linesz;
	unsigned long v, end;
	int ret = 0;

	if (len > CACHEFLUSH_MAX_LEN && !capable(CAP_SYS_ADMIN))
		return -EPERM;

	if (!access_ok(addr, len))
		return -EFAULT;

	switch (operation) {
	case CACHE_IFLUSH:
		end = (unsigned long)addr + len;
		for (v = (unsigned long)addr & ~(linesz - 1);
		     v < end && !ret; v += linesz) {
			ret = flush_icache_user_line(v);
			if (!(v & (PAGE_SIZE - 1))) {
				cond_resched();
				if (fatal_signal_pending(current))
					break;
			}
		}
		flush_write_buffer();
		return ret;
	default:
		return -EINVAL;
	}
}

void copy_to_user_page(struct vm_area_struct *vma, struct page *page,
		unsigned long vaddr, void *dst, const void *src,
		unsigned long len)
{
	memcpy(dst, src, len);
	if (vma->vm_flags & VM_EXEC)
		flush_icache_range((unsigned long)dst,
				(unsigned long)dst + len);
}
