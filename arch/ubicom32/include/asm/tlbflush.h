/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_TLBFLUSH_H
#define _ASM_UBICOM32_TLBFLUSH_H

#include <linux/mm.h>
#include <asm/mmu.h>

extern void tlb_purge_all(void);
extern void tlb_purge_page(unsigned int asid, unsigned long address, int execute);
extern void tlb_purge_range(unsigned int asid, unsigned long start,
			    unsigned long end, int execute);
extern void tlb_purge_asid(unsigned int asid);
extern void tlb_update_entry(int target, unsigned int asid, unsigned long addr,
			     pte_t pte);
extern void tlb_asid_set_bank(int bits, int bank);

static inline void flush_tlb_all(void)
{
	tlb_purge_all();
}

static inline void flush_tlb_mm(struct mm_struct *mm)
{
	tlb_purge_asid(mm->context.asid);
}

/* Always purge the instruction TLB as well, VM_EXEC may be changing. */
static inline void flush_tlb_range(struct vm_area_struct *vma,
				   unsigned long start, unsigned long end)
{
	tlb_purge_range(vma->vm_mm->context.asid, start, end, 1);
}

static inline void flush_tlb_page(struct vm_area_struct *vma, unsigned long addr)
{
	tlb_purge_page(vma->vm_mm->context.asid, addr, 1);
}

static inline void flush_tlb_kernel_range(unsigned long start, unsigned long end)
{
	tlb_purge_range(UBICOM32_ASID_KERNEL, start, end, 1);
}

#endif /* _ASM_UBICOM32_TLBFLUSH_H */
