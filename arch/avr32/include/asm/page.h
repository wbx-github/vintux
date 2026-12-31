/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2004-2006 Atmel Corporation
 */
#ifndef __ASM_AVR32_PAGE_H
#define __ASM_AVR32_PAGE_H

#include <vdso/page.h>

#define PTE_MASK	PAGE_MASK

#include <asm/addrspace.h>

#ifndef __ASSEMBLER__

extern void clear_page(void *to);
extern void copy_page(void *to, void *from);

#define clear_user_page(page, vaddr, pg)	clear_page(page)
#define copy_user_page(to, from, vaddr, pg)	copy_page(to, from)

/*
 * These are used to make use of C type-checking..
 */
typedef struct { unsigned long pte; } pte_t;
typedef struct { unsigned long pgd; } pgd_t;
typedef struct { unsigned long pgprot; } pgprot_t;
typedef struct page *pgtable_t;

#define pte_val(x)		((x).pte)
#define pgd_val(x)		((x).pgd)
#define pgprot_val(x)		((x).pgprot)

#define __pte(x)		((pte_t) { (x) })
#define __pgd(x)		((pgd_t) { (x) })
#define __pgprot(x)		((pgprot_t) { (x) })

#endif /* !__ASSEMBLER__ */

/*
 * The hardware maps the virtual addresses 0x80000000 -> 0x9fffffff
 * permanently to the physical addresses 0x00000000 -> 0x1fffffff when
 * segmentation is enabled. We want to make use of this in order to
 * minimize TLB pressure.
 */
#define PAGE_OFFSET		(0x80000000UL)

/*
 * ALSA uses virt_to_page() on DMA pages, which I'm not entirely sure
 * is a good idea. Anyway, we can't simply subtract PAGE_OFFSET here
 * in that case, so we'll have to mask out the three most significant
 * bits of the address instead...
 *
 * What's the difference between __pa() and virt_to_phys() anyway?
 */
#define __pa(x)		PHYSADDR(x)
#define __va(x)		((void *)(P1SEGADDR((unsigned long)(x))))

#ifndef __ASSEMBLER__

#define ARCH_PFN_OFFSET		(CONFIG_PHYS_OFFSET >> PAGE_SHIFT)

static inline unsigned long virt_to_pfn(const void *kaddr)
{
	return __pa(kaddr) >> PAGE_SHIFT;
}

#define virt_to_page(kaddr)	pfn_to_page(virt_to_pfn((const void *)(kaddr)))
#define virt_addr_valid(kaddr)						\
	(((unsigned long)(kaddr) >= P1SEG &&				\
	  (unsigned long)(kaddr) < P3SEG) &&				\
	 pfn_valid(virt_to_pfn((const void *)(kaddr))))

#endif /* !__ASSEMBLER__ */

#define VM_DATA_DEFAULT_FLAGS	VM_DATA_FLAGS_NON_EXEC

/*
 * Memory above 0x20000000 can't be addressed directly
 */
#define HIGHMEM_START		0x20000000UL

#include <asm-generic/memory_model.h>
#include <asm-generic/getorder.h>

#endif /* __ASM_AVR32_PAGE_H */
