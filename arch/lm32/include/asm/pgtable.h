/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_LM32_PGTABLE_H
#define _ASM_LM32_PGTABLE_H

#include <asm-generic/pgtable-nopud.h>
#include <asm/page.h>

/* there are no page tables, only what the generic code wants to see */
#define pgd_present(pgd)	(1)
#define pgd_none(pgd)		(0)
#define pgd_bad(pgd)		(0)
#define pgd_clear(pgdp)		do { } while (0)
#define pmd_offset(a, b)	((void *)0)

#define PAGE_NONE		__pgprot(0)
#define PAGE_SHARED		__pgprot(0)
#define PAGE_COPY		__pgprot(0)
#define PAGE_READONLY		__pgprot(0)
/* zero is not a valid protection for execmem */
#define PAGE_KERNEL		__pgprot(1)

#define swapper_pg_dir		((pgd_t *)0)

extern unsigned long empty_zero_page[];
#define ZERO_PAGE(vaddr)	(virt_to_page(empty_zero_page))

/* vmalloc() memory comes from the page allocator */
#define VMALLOC_START		PAGE_OFFSET
#define VMALLOC_END		0xffffffff

#endif /* _ASM_LM32_PGTABLE_H */
