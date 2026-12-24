/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2017-2023 Kalray Inc.
 * Author(s): Guillaume Thouvenin
 *            Clement Leger
 */

#ifndef _ASM_KVX_PGALLOC_H
#define _ASM_KVX_PGALLOC_H

#include <linux/mm.h>
#include <asm/tlb.h>

#include <asm-generic/pgalloc.h>	/* for pte_{alloc,free}_one */

/**
 * PGD
 */

static inline
pgd_t *pgd_alloc(struct mm_struct *mm)
{
	pgd_t *pgd;

	pgd = __pgd_alloc(mm, get_order(PTRS_PER_PGD * sizeof(pgd_t)));
	if (unlikely(pgd == NULL))
		return NULL;

	/* Copy kernel mappings */
	memcpy(pgd + USER_PTRS_PER_PGD,
	       init_mm.pgd + USER_PTRS_PER_PGD,
	       (PTRS_PER_PGD - USER_PTRS_PER_PGD) * sizeof(pgd_t));

	return pgd;
}

/**
 * PUD
 */

static inline void pud_populate(struct mm_struct *mm, pud_t *pud, pmd_t *pmd)
{
	unsigned long pfn = virt_to_pfn(pmd);

	set_pud(pud, __pud((unsigned long)pfn << PAGE_SHIFT));
}

/**
 * PMD
 */

static inline void pmd_populate_kernel(struct mm_struct *mm,
	pmd_t *pmd, pte_t *pte)
{
	unsigned long pfn = virt_to_pfn(pte);

	set_pmd(pmd, __pmd((unsigned long)pfn << PAGE_SHIFT));
}

static inline void pmd_populate(struct mm_struct *mm,
	pmd_t *pmd, pgtable_t pte)
{
	unsigned long pfn = virt_to_pfn(page_address(pte));

	set_pmd(pmd, __pmd((unsigned long)pfn << PAGE_SHIFT));
}

#if CONFIG_PGTABLE_LEVELS > 2
/*
 * The page table is walked by the TLB refill handler of the other CPUs, so it
 * must not be freed before the TLB flush, i.e. before the IPI is acknowledged.
 */
#define __pmd_free_tlb(tlb, pmd, addr)	\
	tlb_remove_ptdesc((tlb), virt_to_ptdesc(pmd))
#endif /* CONFIG_PGTABLE_LEVELS > 2 */

/**
 * PTE
 */

#define __pte_free_tlb(tlb, pte, buf)	\
	tlb_remove_ptdesc((tlb), page_ptdesc(pte))

#endif /* _ASM_KVX_PGALLOC_H */
