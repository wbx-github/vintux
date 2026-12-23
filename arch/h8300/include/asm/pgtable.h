/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _H8300_PGTABLE_H
#define _H8300_PGTABLE_H

#include <asm-generic/pgtable-nopud.h>
#include <asm/page.h>

extern void paging_init(void);

/* these mean nothing to !MMU */
#define pgd_present(pgd)	(1)
#define pgd_none(pgd)		(0)
#define pgd_bad(pgd)		(0)
#define pgd_clear(pgdp)		do { } while (0)
#define pmd_offset(a, b)	((void *)0)

#define PAGE_NONE		__pgprot(0)
#define PAGE_SHARED		__pgprot(0)
#define PAGE_COPY		__pgprot(0)
#define PAGE_READONLY		__pgprot(0)
#define PAGE_KERNEL		__pgprot(1)	/* execmem_init() wants != 0 */

#define pgprot_writecombine(prot)	(prot)
#define pgprot_noncached(prot)		(prot)

#define swapper_pg_dir		((pgd_t *)0)

/*
 * ZERO_PAGE is a global shared page that is always zero: used
 * for zero-mapped memory areas etc..
 */
extern unsigned long empty_zero_page[];
#define ZERO_PAGE(vaddr)	(virt_to_page(empty_zero_page))

/*
 * All 32bit addresses are effectively valid for vmalloc...
 * Sort of meaningless for non-VM targets, but must not be 0 for
 * execmem_init().
 */
#define VMALLOC_START		_AC(CONFIG_RAMBASE, UL)
#define VMALLOC_END		0xffffffff

#endif /* _H8300_PGTABLE_H */
