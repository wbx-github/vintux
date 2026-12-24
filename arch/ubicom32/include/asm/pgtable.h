/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_PGTABLE_H
#define _ASM_UBICOM32_PGTABLE_H

#include <asm/page.h>
#include <asm/segment.h>
#include <asm/ubicom32.h>

#include <asm-generic/pgtable-nopmd.h>

#define VMALLOC_START		((unsigned long)UBICOM32_FDPIC_KERNEL_START)
#define VMALLOC_END		((unsigned long)UBICOM32_FDPIC_KERNEL_END)

/*
 * Two levels, a page of 16 KB holds 4096 PTEs and maps 64 MB.  The page
 * directory has 64 entries.
 */
#define PTE_SHIFT		(PAGE_SHIFT)
#define BITS_PER_PTE		(PAGE_SHIFT - 2)
#define PTRS_PER_PTE		(1 << BITS_PER_PTE)

#define PGDIR_SHIFT		(BITS_PER_PTE + PTE_SHIFT)
#define PGDIR_SIZE		(1UL << PGDIR_SHIFT)
#define PGDIR_MASK		(~(PGDIR_SIZE - 1))

#define BITS_PER_PGD		(32 - PGDIR_SHIFT)
#define PTRS_PER_PGD		(1 << BITS_PER_PGD)

/*
 * Bits of a PTE.  Bits 0 to 6 are known to the hardware or to the software TLB
 * thread, the others belong to Linux.
 */
#define PTE_VALID		(1 << 0)
#define PTE_USER		(1 << 1)
#define PTE_EXECUTE		(1 << 2)
#define PTE_WRITE		(1 << 3)
#define PTE_READ		(1 << 4)
#define PTE_NONCACHED		(1 << 5)
#define PTE_PTEC_FILL		(1 << 6)	/* set by the TLB thread */

#define L_PTE_PRESENT		(PTE_VALID)
#define L_PTE_YOUNG		(PTE_PTEC_FILL)
#define L_PTE_DIRTY		(1 << 8)
#define L_PTE_READ		(PTE_READ)
#define L_PTE_WRITE		(PTE_WRITE)
#define L_PTE_USER		(PTE_USER)
#define L_PTE_EXEC		(PTE_EXECUTE)

#define _PAGE_KERNEL		(L_PTE_PRESENT | L_PTE_READ | L_PTE_WRITE | \
				 L_PTE_DIRTY)
#define PAGE_KERNEL		__pgprot(_PAGE_KERNEL)
#define PAGE_KERNEL_EXEC	__pgprot(_PAGE_KERNEL | L_PTE_EXEC)
#define PAGE_KERNEL_NOCACHE	__pgprot(_PAGE_KERNEL | PTE_NONCACHED)
#define PAGE_SHARED		__pgprot(L_PTE_PRESENT | L_PTE_USER | \
					 L_PTE_READ | L_PTE_WRITE)

#define _PAGE_CHG_MASK		(PAGE_MASK | L_PTE_DIRTY | L_PTE_YOUNG | \
				 PTE_NONCACHED)

#ifndef __ASSEMBLY__

struct vm_area_struct;
struct vm_fault;
struct mm_struct;

extern pgd_t swapper_pg_dir[PTRS_PER_PGD];
extern unsigned long empty_zero_page;
#define ZERO_PAGE(vaddr)	virt_to_page((void *)empty_zero_page)

/*
 * set_pte()
 *	Write a PTE entry.
 *
 * The TLB thread reads the PTEs, so the write has to be a single access.
 */
static inline void set_pte(pte_t *ptep, pte_t pte)
{
	WRITE_ONCE(*ptep, pte);
}

#define pte_ERROR(e) \
	pr_err("%s:%d: bad pte %08lx.\n", __FILE__, __LINE__, pte_val(e))
#define pgd_ERROR(e) \
	pr_err("%s:%d: bad pgd %08lx.\n", __FILE__, __LINE__, pgd_val(e))

#define PFN_PTE_SHIFT		PAGE_SHIFT
#define pfn_pte(pfn, prot)	__pte(((pfn) << PAGE_SHIFT) | pgprot_val(prot))
#define pte_pfn(x)		(pte_val(x) >> PAGE_SHIFT)
#define pte_page(x)		pfn_to_page(pte_pfn(x))
#define pte_none(x)		(pte_val(x) == 0)
#define pte_present(x)		(pte_val(x) & L_PTE_PRESENT)
#define pte_clear(mm, addr, xp)	set_pte((xp), __pte(0))

static inline int pte_young(pte_t pte)
{
	return pte_val(pte) & L_PTE_YOUNG;
}

static inline int pte_write(pte_t pte)
{
	return pte_val(pte) & L_PTE_WRITE;
}

static inline int pte_dirty(pte_t pte)
{
	return pte_val(pte) & L_PTE_DIRTY;
}

#define PTE_BIT_FUNC(fn, op) \
static inline pte_t pte_##fn(pte_t pte) { pte_val(pte) op; return pte; }

PTE_BIT_FUNC(mkclean,		&= ~L_PTE_DIRTY)
PTE_BIT_FUNC(mkold,		&= ~L_PTE_YOUNG)
PTE_BIT_FUNC(wrprotect,		&= ~L_PTE_WRITE)
PTE_BIT_FUNC(mkdirty,		|= L_PTE_DIRTY)
PTE_BIT_FUNC(mkyoung,		|= L_PTE_YOUNG)
PTE_BIT_FUNC(mkwrite_novma,	|= L_PTE_WRITE)

static inline pte_t pte_modify(pte_t pte, pgprot_t newprot)
{
	pte_val(pte) = (pte_val(pte) & _PAGE_CHG_MASK) | pgprot_val(newprot);
	return pte;
}

#define pgprot_noncached(prot)	__pgprot(pgprot_val(prot) | PTE_NONCACHED)

/*
 * Swap entries
 *
 *	bit	0	: L_PTE_PRESENT, must be zero
 *	bit	1	: exclusive marker
 *	bits	3-7	: swap type
 *	bits	8-31	: swap offset
 */
#define PTE_SWAP_EXCLUSIVE	(1 << 1)
#define PTE_SWAP_TYPE_SHIFT	3
#define PTE_SWAP_OFFSET_SHIFT	8

#define __swp_type(x)		(((x).val >> PTE_SWAP_TYPE_SHIFT) & 0x1f)
#define __swp_offset(x)		((x).val >> PTE_SWAP_OFFSET_SHIFT)
#define __swp_entry(type, offset)					\
	((swp_entry_t) { ((offset) << PTE_SWAP_OFFSET_SHIFT) |		\
			 (((type) & 0x1f) << PTE_SWAP_TYPE_SHIFT) })
#define __pte_to_swp_entry(pte)	((swp_entry_t) { pte_val(pte) })
#define __swp_entry_to_pte(x)	__pte((x).val)

static inline bool pte_swp_exclusive(pte_t pte)
{
	return pte_val(pte) & PTE_SWAP_EXCLUSIVE;
}

PTE_BIT_FUNC(swp_mkexclusive,	|= PTE_SWAP_EXCLUSIVE)
PTE_BIT_FUNC(swp_clear_exclusive, &= ~PTE_SWAP_EXCLUSIVE)

/*
 * The page middle directory is folded into the page directory.  An entry holds
 * the address of a page of PTEs and PTE_VALID.
 */
#undef __pmd
#define __pmd(x)		((pmd_t) { { { __pgd(x) } } })
#define pmd_none(pmd)		(pmd_val(pmd) == 0)
#define pmd_present(pmd)	(pmd_val(pmd) & PTE_VALID)
#define pmd_bad(pmd)		((pmd_val(pmd) & (~PAGE_MASK & ~PTE_PTEC_FILL)) \
				 != _PMD_TABLE)
#define _PMD_TABLE		(L_PTE_PRESENT | L_PTE_READ | L_PTE_WRITE)
#define pmd_pfn(pmd)		(pmd_val(pmd) >> PAGE_SHIFT)
#define pmd_page(pmd)		pfn_to_page(pmd_pfn(pmd))
#define pmd_page_vaddr(pmd)	((unsigned long)__va(pmd_val(pmd) & PAGE_MASK))

static inline void set_pmd(pmd_t *pmdp, pmd_t pmd)
{
	WRITE_ONCE(*pmdp, pmd);
}

#define pmd_clear(pmdp)		set_pmd((pmdp), __pmd(0))

/*
 * ptep_get_and_clear()
 *	Clear a PTE while the software TLB thread can not modify it.
 */
#define __HAVE_ARCH_PTEP_GET_AND_CLEAR
extern pte_t tlb_ptep_get_and_clear(pte_t *ptep);
static inline pte_t ptep_get_and_clear(struct mm_struct *mm, unsigned long addr,
				       pte_t *ptep)
{
	return tlb_ptep_get_and_clear(ptep);
}

extern void update_mmu_cache_range(struct vm_fault *vmf,
				   struct vm_area_struct *vma,
				   unsigned long addr, pte_t *ptep,
				   unsigned int nr);
#define update_mmu_cache(vma, addr, ptep) \
	update_mmu_cache_range(NULL, vma, addr, ptep, 1)

extern void paging_init(void);
extern void init_kernel_page_tables(void);

/* see arch/ubicom32/mm/elf-fdpic.c */
#define HAVE_ARCH_UNMAPPED_AREA

#endif /* __ASSEMBLY__ */

#endif /* _ASM_UBICOM32_PGTABLE_H */
