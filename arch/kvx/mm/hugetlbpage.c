// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2017-2023 Kalray Inc.
 * Author(s): Guillaume Thouvenin
 *            Clement Leger
 *            Jean-Christophe Pince
 */

#include <linux/bits.h>
#include <linux/mm.h>
#include <linux/hugetlb.h>

#include <asm/mmu.h>
#include <asm/page.h>

/*
 * Huge pages of 64K are held in the PTE table and use 16 contiguous entries.
 * Huge pages of 512M are held in the PMD table and use 256 contiguous entries.
 * Huge pages of 2M use only one entry in the PMD table.
 *
 * As the generic code computes the page from any of these entries, without
 * knowing that they are part of a bigger page, each entry must hold the PFN of
 * its own chunk. The TLB refill code aligns the PFN on the page size.
 */
static unsigned int nr_cont_entries(unsigned long size, unsigned long *entry_size)
{
	switch (size) {
	case KVX_PAGE_64K_SIZE:
		*entry_size = PAGE_SIZE;
		return KVX_PAGE_64K_NR_CONT;
	case KVX_PAGE_512M_SIZE:
		*entry_size = PMD_SIZE;
		return KVX_PAGE_512M_NR_CONT;
	default:
		*entry_size = size;
		return 1;
	}
}

/* Same as nr_cont_entries() but use the page size that is held in the PTE */
static unsigned int pte_nr_cont_entries(pte_t pte, unsigned long *entry_size)
{
	unsigned int ps = (pte_val(pte) & KVX_PAGE_SZ_MASK) >> KVX_PAGE_SZ_SHIFT;

	return nr_cont_entries(BIT(get_page_size_shift(ps)), entry_size);
}

static pte_t pte_advance_size(pte_t pte, unsigned long size)
{
	return __pte(pte_val(pte) + (PHYS_PFN(size) << KVX_PFN_SHIFT));
}

static void set_cont_ptes(struct mm_struct *mm, unsigned long addr, pte_t *ptep,
			  pte_t pte, unsigned int nr_cont,
			  unsigned long entry_size)
{
	unsigned int i;

	for (i = 0; i < nr_cont; i++, ptep++, addr += entry_size) {
		set_pte(ptep, pte);
		pte = pte_advance_size(pte, entry_size);
	}
}

pte_t huge_ptep_get(struct mm_struct *mm, unsigned long addr, pte_t *ptep)
{
	pte_t orig_pte = ptep_get(ptep);
	unsigned long entry_size;
	unsigned int nr_cont;

	if (!pte_present(orig_pte))
		return orig_pte;

	/* Gather dirty and young from all the entries */
	nr_cont = pte_nr_cont_entries(orig_pte, &entry_size);
	while (--nr_cont) {
		pte_t pte = ptep_get(++ptep);

		if (pte_dirty(pte))
			orig_pte = pte_mkdirty(orig_pte);
		if (pte_young(pte))
			orig_pte = pte_mkyoung(orig_pte);
	}

	return orig_pte;
}

void set_huge_pte_at(struct mm_struct *mm, unsigned long addr,
		     pte_t *ptep, pte_t pte, unsigned long sz)
{
	unsigned long entry_size;
	unsigned int nr_cont, i;

	nr_cont = nr_cont_entries(sz, &entry_size);

	if (!pte_present(pte)) {
		/* Swap like entry (migration, poison...), there is no PFN */
		for (i = 0; i < nr_cont; i++, ptep++)
			set_pte(ptep, pte);
		return;
	}

	set_cont_ptes(mm, addr, ptep, pte, nr_cont, entry_size);
}

void huge_pte_clear(struct mm_struct *mm, unsigned long addr, pte_t *ptep,
		    unsigned long sz)
{
	unsigned long entry_size;
	unsigned int nr_cont, i;

	nr_cont = nr_cont_entries(sz, &entry_size);

	for (i = 0; i < nr_cont; i++, ptep++, addr += entry_size)
		pte_clear(mm, addr, ptep);
}

/* Clear all the entries and return the first one with merged dirty/young */
static pte_t get_clear_cont_ptes(struct mm_struct *mm, unsigned long addr,
				 pte_t *ptep, unsigned int nr_cont,
				 unsigned long entry_size)
{
	pte_t orig_pte = ptep_get_and_clear(mm, addr, ptep);

	while (--nr_cont) {
		pte_t pte;

		ptep++;
		addr += entry_size;
		pte = ptep_get_and_clear(mm, addr, ptep);

		if (pte_dirty(pte))
			orig_pte = pte_mkdirty(orig_pte);
		if (pte_young(pte))
			orig_pte = pte_mkyoung(orig_pte);
	}

	return orig_pte;
}

pte_t huge_ptep_get_and_clear(struct mm_struct *mm, unsigned long addr,
			      pte_t *ptep, unsigned long sz)
{
	unsigned long entry_size;
	unsigned int nr_cont;
	pte_t pte;

	nr_cont = nr_cont_entries(sz, &entry_size);
	pte = get_clear_cont_ptes(mm, addr, ptep, nr_cont, entry_size);

	flush_tlb_mm(mm);

	return pte;
}

int huge_ptep_set_access_flags(struct vm_area_struct *vma,
			       unsigned long addr, pte_t *ptep,
			       pte_t pte, int dirty)
{
	struct mm_struct *mm = vma->vm_mm;
	unsigned long entry_size;
	unsigned int nr_cont;
	pte_t orig_pte;

	nr_cont = pte_nr_cont_entries(pte, &entry_size);

	/* Make sure we don't lose the dirty or young state */
	orig_pte = huge_ptep_get(mm, addr, ptep);
	if (pte_dirty(orig_pte))
		pte = pte_mkdirty(pte);
	if (pte_young(orig_pte))
		pte = pte_mkyoung(pte);

	if (pte_same(orig_pte, pte))
		return 0;

	set_cont_ptes(mm, addr, ptep, pte, nr_cont, entry_size);
	flush_tlb_page(vma, addr);

	return 1;
}

void huge_ptep_set_wrprotect(struct mm_struct *mm,
			     unsigned long addr, pte_t *ptep)
{
	unsigned long entry_size;
	unsigned int nr_cont, i;

	nr_cont = pte_nr_cont_entries(ptep_get(ptep), &entry_size);

	for (i = 0; i < nr_cont; i++, ptep++, addr += entry_size)
		ptep_set_wrprotect(mm, addr, ptep);
}

pte_t huge_ptep_clear_flush(struct vm_area_struct *vma,
			    unsigned long addr, pte_t *ptep)
{
	unsigned long entry_size;
	unsigned int nr_cont;
	pte_t pte;

	nr_cont = pte_nr_cont_entries(ptep_get(ptep), &entry_size);
	pte = get_clear_cont_ptes(vma->vm_mm, addr, ptep, nr_cont, entry_size);

	flush_tlb_page(vma, addr);

	return pte;
}

pte_t arch_make_huge_pte(pte_t entry, unsigned int shift,
			 vm_flags_t flags)
{
	unsigned long ptev;

	ptev = pte_val(entry) & ~(KVX_PAGE_SZ_MASK);

	switch (shift) {
	case KVX_PAGE_64K_SHIFT:
		ptev |= _PAGE_SZ_64K;
		break;
	case KVX_PAGE_2M_SHIFT:
		ptev |= _PAGE_SZ_2M;
		break;
	case KVX_PAGE_512M_SHIFT:
		ptev |= _PAGE_SZ_512M;
		break;
	default:
		ptev = 0;
		pr_err("huge page shift %d not supported\n", shift);
		BUG();
	}

	return pte_mkhuge(__pte(ptev));
}

pte_t *huge_pte_alloc(struct mm_struct *mm, struct vm_area_struct *vma,
		      unsigned long addr,
		      unsigned long size)
{
	pgd_t *pgd;
	p4d_t *p4d;
	pud_t *pud;
	pmd_t *pmd;

	pgd = pgd_offset(mm, addr);
	p4d = p4d_alloc(mm, pgd, addr);
	if (!p4d)
		return NULL;

	pud = pud_alloc(mm, p4d, addr);
	if (!pud)
		return NULL;

	pmd = pmd_alloc(mm, pud, addr);
	if (!pmd)
		return NULL;

	if (size > KVX_PAGE_64K_SIZE)
		return (pte_t *)pmd;

	return pte_alloc_huge(mm, pmd, addr);
}

/**
 * huge_pte_offset - get the offset of the huge page
 * @mm: the memory structure
 * @addr: the address
 * @size: size of the memory area
 *
 * On kvx the huge page are backed on PMD or PTE depending of the size of the
 * huge page. Huge pages larger or equal to 2Mo are backed on PMD, smaller are
 * backed on PTE.
 *
 * Return: pointer to the huge page if it exists, NULL otherwise.
 */
pte_t *huge_pte_offset(struct mm_struct *mm,
		       unsigned long addr,
		       unsigned long size)
{
	pgd_t *pgd;
	p4d_t *p4d;
	pud_t *pud;
	pmd_t *pmd;
	pte_t *pte;

	/*
	 * 64Ko and 512Mo huge pages require the usage of contiguous page so
	 * we need to be aligned for this pages in order to get the right
	 * offset (ie the offset of the first index of contiguous pages).
	 */
	if (size == KVX_PAGE_64K_SIZE)
		addr &= KVX_PAGE_64K_MASK;
	else if (size == KVX_PAGE_512M_SIZE)
		addr &= KVX_PAGE_512M_MASK;

	pgd = pgd_offset(mm, addr);
	if (!pgd_present(*pgd))
		return NULL;

	p4d = p4d_offset(pgd, addr);
	if (!p4d_present(*p4d))
		return NULL;

	pud = pud_offset(p4d, addr);
	if (!pud_present(*pud))
		return NULL;

	pmd = pmd_offset(pud, addr);

	if (size == KVX_PAGE_64K_SIZE) {
		/* we need to go deeper in the page table */
		if (pmd_present(*pmd))
			pte = pte_offset_huge(pmd, addr);
		else
			pte = NULL;
	} else {
		pte = (pte_t *)pmd;
	}

	return pte;
}

static int __init hugetlbpage_init(void)
{
#if defined(CONFIG_KVX_4K_PAGES)
	hugetlb_add_hstate(KVX_PAGE_64K_SHIFT - PAGE_SHIFT);
	hugetlb_add_hstate(KVX_PAGE_2M_SHIFT - PAGE_SHIFT);
	hugetlb_add_hstate(KVX_PAGE_512M_SHIFT - PAGE_SHIFT);
#else
	WARN(1, "Huge page not supported yet for 64Ko base page size.\n");
#endif

	return 0;
}
arch_initcall(hugetlbpage_init);

bool __init arch_hugetlb_valid_size(unsigned long size)
{
#if defined(CONFIG_KVX_4K_PAGES)
	switch (size) {
	case KVX_PAGE_64K_SIZE:
	case KVX_PAGE_2M_SIZE:
	case KVX_PAGE_512M_SIZE:
		return true;
	}
#endif

	return false;
}
