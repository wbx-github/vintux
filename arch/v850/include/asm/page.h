/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_PAGE_H
#define _ASM_V850_PAGE_H

#include <linux/const.h>
#include <vdso/page.h>
#include <asm/machdep.h>

#define PAGE_OFFSET		_AC(RAM_ADDR, UL)

#ifndef __ASSEMBLER__

/* These are used to make use of C type-checking.. */
typedef struct { unsigned long pte; } pte_t;
typedef struct { unsigned long pmd; } pmd_t;
typedef struct { unsigned long pgd; } pgd_t;
typedef struct { unsigned long pgprot; } pgprot_t;
typedef struct page *pgtable_t;

#define pte_val(x)		((x).pte)
#define pmd_val(x)		((x).pmd)
#define pgd_val(x)		((x).pgd)
#define pgprot_val(x)		((x).pgprot)

#define __pte(x)		((pte_t) { (x) })
#define __pmd(x)		((pmd_t) { (x) })
#define __pgd(x)		((pgd_t) { (x) })
#define __pgprot(x)		((pgprot_t) { (x) })

#define clear_page(page)			memset((page), 0, PAGE_SIZE)
#define copy_page(to, from)			memcpy((to), (from), PAGE_SIZE)

#define clear_user_page(page, vaddr, pg)	clear_page(page)
#define copy_user_page(to, from, vaddr, pg)	copy_page(to, from)

extern unsigned long memory_start;
extern unsigned long memory_end;

/* No current v850 processor has virtual memory. */
#define __pa(x)			((unsigned long)(x))
#define __va(x)			((void *)(unsigned long)(x))

/* mem_map starts with the first page of the RAM */
#define ARCH_PFN_OFFSET		(PAGE_OFFSET >> PAGE_SHIFT)

static inline unsigned long virt_to_pfn(const void *kaddr)
{
	return __pa(kaddr) >> PAGE_SHIFT;
}

static inline void *pfn_to_virt(unsigned long pfn)
{
	return __va(pfn << PAGE_SHIFT);
}

#define virt_to_page(addr)	pfn_to_page(virt_to_pfn(addr))
#define page_to_virt(page)	pfn_to_virt(page_to_pfn(page))

#define virt_addr_valid(kaddr)	(((unsigned long)(kaddr) >= memory_start) && \
				 ((unsigned long)(kaddr) < memory_end))

#endif /* !__ASSEMBLER__ */

#include <asm-generic/memory_model.h>
#include <asm-generic/getorder.h>

#endif /* _ASM_V850_PAGE_H */
