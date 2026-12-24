// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2017-2023 Kalray Inc.
 * Author(s): Clement Leger
 */

#include <linux/smp.h>
#include <linux/hugetlb.h>
#include <linux/mm_types.h>

#include <asm/cacheflush.h>

#ifdef CONFIG_SMP

struct flush_data {
	unsigned long start;
	unsigned long end;
};

static inline void ipi_flush_icache_range(void *arg)
{
	struct flush_data *ta = arg;

	local_flush_icache_range(ta->start, ta->end);
}

void flush_icache_range(unsigned long start, unsigned long end)
{
	struct flush_data data = {
		.start = start,
		.end = end
	};

	/* Then invalidate L1 icache on all cpus */
	on_each_cpu(ipi_flush_icache_range, &data, 1);
}
EXPORT_SYMBOL(flush_icache_range);

#endif /* CONFIG_SMP */

void dcache_wb_inval_phys_range(phys_addr_t addr, unsigned long len, bool wb,
				bool inval)
{
	if (wb && inval) {
		wbinval_dcache_range(addr, len);
	} else {
		if (inval)
			inval_dcache_range(addr, len);
		if (wb)
			wb_dcache_range(addr, len);
	}
}

static pmd_t *mm_find_pmd_or_leaf(struct mm_struct *mm, unsigned long addr)
{
	pgd_t *pgd;
	p4d_t *p4d;
	pud_t *pud;
	pmd_t *pmd;

	pgd = pgd_offset(mm, addr);
	if (pgd_none(*pgd))
		return NULL;

	p4d = p4d_offset(pgd, addr);
	if (p4d_none(*p4d))
		return NULL;

	pud = pud_offset(p4d, addr);
	if (pud_none(*pud))
		return NULL;

	pmd = pmd_offset(pud, addr);
	if (pmd_none(*pmd))
		return NULL;

	return pmd;
}

static pte_t lookup_pte(struct mm_struct *mm, unsigned long addr)
{
	pmd_t *pmdp, pmd;
	pte_t *ptep, pte;

	pmdp = mm_find_pmd_or_leaf(mm, addr);
	if (!pmdp)
		return __pte(0);

	pmd = READ_ONCE(*pmdp);
	if (pmd_leaf(pmd))
		return __pte(pmd_val(pmd));

	ptep = pte_offset_map(pmdp, addr);
	if (!ptep)
		return __pte(0);

	pte = ptep_get(ptep);
	pte_unmap(ptep);

	return pte;
}

static unsigned long dcache_wb_inval_virt_to_phys(struct vm_area_struct *vma,
						  unsigned long vaddr,
						  unsigned long len,
						  bool wb, bool inval)
{
	unsigned long offset, pgsize;
	phys_addr_t paddr;
	pte_t pte;

	pte = lookup_pte(vma->vm_mm, vaddr);
	if (!pte_present(pte)) {
		/*
		 * Since we did not found a matching pte, return needed
		 * length to be aligned on next page boundary
		 */
		offset = (vaddr & (PAGE_SIZE - 1));
		return PAGE_SIZE - offset;
	}

	/* Handle page sizes correctly */
	pgsize = (pte_val(pte) & KVX_PAGE_SZ_MASK) >> KVX_PAGE_SZ_SHIFT;
	pgsize = BIT(get_page_size_shift(pgsize));

	offset = vaddr & (pgsize - 1);
	len = min(pgsize - offset, len);
	/* Entries of contiguous huge pages hold the PFN of their own chunk */
	paddr = ALIGN_DOWN(PFN_PHYS(pte_pfn(pte)), pgsize);

	dcache_wb_inval_phys_range(paddr + offset, len, wb, inval);

	return len;
}

int dcache_wb_inval_virt_range(unsigned long vaddr, unsigned long len, bool wb,
			       bool inval)
{
	unsigned long end = vaddr + len;
	unsigned long vma_end;
	struct vm_area_struct *vma;
	unsigned long rlen;
	struct mm_struct *mm = current->mm;

	/* necessary for find_vma */
	mmap_read_lock(mm);

	/*
	 * Verify that the specified address region actually belongs to this
	 * process.
	 */
	while (vaddr < end) {
		vma = find_vma(current->mm, vaddr);
		if (vma == NULL || vaddr < vma->vm_start) {
			mmap_read_unlock(mm);
			return -EFAULT;
		}
		vma_end = min(end, vma->vm_end);
		while (vaddr < vma_end) {
			rlen = dcache_wb_inval_virt_to_phys(vma, vaddr, len, wb, inval);
			len -= rlen;
			vaddr += rlen;
		}
	}

	mmap_read_unlock(mm);

	return 0;
}
