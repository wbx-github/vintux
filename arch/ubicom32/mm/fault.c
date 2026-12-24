// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/mm/fault.c
 *   Ubicom32 architecture page fault implementation.
 *
 * (C) Copyright 2009, Ubicom, Inc.
 *  Copyright (C) 1998  D. Jeff Dionne <jeff@lineo.ca>,
 *  Copyright (C) 2000  Lineo, Inc.  (www.lineo.com)
 *
 *  Based on:
 *
 *  linux/arch/m68k/mm/fault.c
 *
 *  Copyright (C) 1995  Hamish Macdonald
 *
 * This file is part of the Ubicom32 Linux Kernel Port.
 *
 * The Ubicom32 Linux Kernel Port is free software: you can redistribute
 * it and/or modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, either version 2 of the
 * License, or (at your option) any later version.
 *
 * The Ubicom32 Linux Kernel Port is distributed in the hope that it
 * will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See
 * the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with the Ubicom32 Linux Kernel Port.  If not,
 * see <http://www.gnu.org/licenses/>.
 *
 * Ubicom32 implementation derived from (with many thanks):
 *   arch/m68knommu
 *   arch/blackfin
 *   arch/parisc
 */

#include <linux/extable.h>
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/perf_event.h>
#include <linux/ptrace.h>
#include <linux/sched/debug.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/uaccess.h>

#include <asm/fault.h>
#include <asm/processor.h>
#include <asm/traps.h>
#include <asm/pgtable.h>
#include <asm/mmu_hardware.h>
#include <asm/tlb_hw.h>
#include <asm/mmu_context.h>

/*
 * Uncomment the define of VM_TRACE_DEBUG to display debugging information.
 */
// #define VM_TRACE_DEBUG 1

#if defined(CONFIG_DEBUG_VM)
#define STATIC
#else
#define STATIC static
#endif

/*
 * Create a macro for trace level debugging.  Critical messages
 * directly use printk since we don't turn those off.
 */
#if !defined(VM_TRACE_DEBUG)
#define fault_printk(...)
#else

#define FAULT_DBG_ERROR 10
#define FAULT_DBG_TRACE 20
STATIC unsigned int fault_dbg_lvl = 10;
#define fault_printk(lvl, printkargs...)	\
	if ((lvl) <= fault_dbg_lvl) {		\
		printk(KERN_INFO printkargs);	\
	}
#endif

/*
 * fault_terminate()
 *	Terminate the current process using do_exit(SIGKILL).
 *
 * This code prints a trap marker and then terminates the current process.  Even if the 
 * code is executing in the kernel, we assume that this is a bad pointer from the user
 * and we only take out the one processes that got us here.
 */
STATIC void fault_terminate(struct pt_regs *regs, unsigned long missqw0, unsigned long missqw1) 
{
	/*
	 * This is an unrecoverable error, break spinlocks, printk, and die.
	 */
	bust_spinlocks(1);
	if (user_mode(regs)) {
		printk(KERN_ALERT "\nUser Mode Page Fault\n");
	} else {
		printk(KERN_ALERT "\nKernel Mode Page Fault\n");
	}

	printk(KERN_ALERT "\tmissqw0: %08lx, missqw1: %08lx\n", missqw0, missqw1);

	printk(KERN_ALERT "\ttid: %08lx, pgd: %08lx\n",
			MMU_MISSQW0_TNUM_GET(missqw0),
        		MMU_MISSQW0_PGD_GET(missqw0) << MMU_MISSQW0_PGD_SHIFT);
	printk(KERN_ALERT "\tasid: %08lx, addr: %08lx\n",
			MMU_MISSQW1_ASID_GET(missqw1),
			MMU_MISSQW1_VPN_GET(missqw1) << MMU_VPN_SHIFT);
	printk(KERN_ALERT "\ttype: %s, src: %s, op: %s\n",
			MMU_MISSQW0_TYPE_GET(missqw0) ? "priv" : "miss",
			MMU_MISSQW0_SRC_GET(missqw0) ? "data" : "inst",
			MMU_MISSQW0_OP_GET(missqw0) ? "write" : "read-exe");

	die("Page Fault Terminate", regs, 0);
	make_task_dead(SIGKILL);
}

/*
 * fault_pte()
 *	Obtain the pte corresponding to the fault.
 */
STATIC pte_t *fault_pte(pgd_t *pgd, unsigned long address)
{
	pmd_t *pmd = tlb_pmd_offset(pgd, address);

	if (unlikely(!pmd_present(*pmd))) {
		return 0;
	}
	return tlb_pte_offset(pmd, address);
}

#if defined(CONFIG_DEBUG_VM)
/*
 * fault_is_resolved()
 *	Return true if the fault appears to be resolved.
 */
STATIC int fault_is_resolved(struct pt_regs *regs,
			 unsigned long missqw0,
			 unsigned long missqw1)
{
	pgd_t *pgd;
	pmd_t *pmd;
	pte_t *ptep;
	unsigned long address;
	unsigned long src = MMU_MISSQW1_SRC_GET(missqw1);
	unsigned long op = MMU_MISSQW0_OP_GET(missqw0);

	/*
	 * Potential hardware bug, check if this is an ifetch with a write op.
	 * If so, we will be in an infinite loop.  check here because this
	 * is under debug.
	 */
	if ((src == 0) && (op == 1)) {
		printk(KERN_CRIT "iftech/write: missqw0=%lx, missqw1=%lx\n",
		       missqw0, missqw1);
		return 0;
	}

	/*
	 * See if we now have a valid pte?
	 */
	pgd = (pgd_t *)(MMU_MISSQW0_PGD_GET(missqw0) << MMU_MISSQW0_PGD_SHIFT);
	address =  (unsigned long)(MMU_MISSQW1_VPN_GET(missqw1) << MMU_VPN_SHIFT);
	pmd = tlb_pmd_offset(pgd, address);
	if (unlikely(pmd_none(*pmd)) || (unlikely(pmd_bad(*pmd)))) {
		printk(KERN_CRIT "address[0x%lx] pgd[%p] pmd[%p] is empty\n",
		       address, pgd, pmd);
		return 0;
	}

	ptep = tlb_pte_offset(pmd, address);
	if (unlikely(pte_none(*ptep)) || (unlikely(pte_bad(*ptep)))) {
		printk(KERN_CRIT "address[0x%lx] pgd[%p] pmd[%p] pte[%p] is empty\n",
		       address, pgd, pmd, ptep);
		return 0;
	}

	if (unlikely(!pte_present(*ptep))) {
		printk(KERN_CRIT "address[0x%lx] pgd[%p] pmd[%p] pte[%p] is invalid: 0x%lx\n",
		       address, pgd, pmd, ptep, pte_val(*ptep));
		return 0;
	}

	if (MMU_MISSQW0_OP_GET(missqw0) && !pte_write(*ptep)) {
		printk(KERN_CRIT "address[0x%lx] pgd[%p] pmd[%p] pte[%p] write requested but not given: 0x%lx\n",
		       address, pgd, pmd, ptep, pte_val(*ptep));
		/* Fall through, not as critical */
	}

	fault_printk(FAULT_DBG_TRACE, "FAULT[%d]: ti[%p], missqw0=%08lx, missqw1=%08lx, resolved!\n", 
	       raw_smp_processor_id(), (void *)current_thread_info(), missqw0, missqw1);
	return 1;
}
#endif

/*
 * fault_is_priv()
 *	Return true if the fault is a privilege violation.
 */
STATIC int fault_is_priv(struct pt_regs *regs,
			 unsigned long missqw0, 
			 unsigned long missqw1,
			 pgd_t *pgd)
{
	pte_t *ptep;
	unsigned long address;

	/*
	 * If the PTE is a supervisory PTE and we are in user_mode()
	 * declare this as a privilege violation.
	 */
	address =  (unsigned long)(MMU_MISSQW1_VPN_GET(missqw1) << MMU_VPN_SHIFT);
	ptep = fault_pte(pgd, address);
	if (!ptep) {
		return 0;
	}

	if (!pte_present(*ptep)) {
		return 0;
	}

	if (user_mode(regs) && ((pte_val(*ptep) & L_PTE_USER) == 0)) {
		fault_printk(FAULT_DBG_ERROR, "FAULT[%d]: user_mode and address: %08lx, pte[%p]=%lx\n",
			     raw_smp_processor_id(),
			     (unsigned long)address,
			     ptep,
			     pte_val(*ptep));
		return 1;
	}
	return 0;
}

/*
 * fault_access_type()
 *	Return the VM flags related information for this access type.
 *
 */
STATIC unsigned long fault_access_type(unsigned long missqw0, unsigned long missqw1)
{
	/*
	 * If the missqw1 src is a 0, this is an ifetch failure.
	 */
	unsigned long src = MMU_MISSQW1_SRC_GET(missqw1);
	if (src == 0) {
		return VM_EXEC;
	}
	
	return (MMU_MISSQW0_OP_GET(missqw0) ? VM_WRITE : VM_READ);
}

/*
 * fault_as_soft_tlb()
 *	If the fault is just a miss, re-write the entry using a new ASID.
 *
 * If we have faulted here because this is a miss, the Software TLB
 * needs us to assign a new ASID value and then write the entry.
 */
STATIC int fault_as_soft_tlb(struct mm_struct *mm, unsigned long address, unsigned long missqw0, unsigned long missqw1)
{
	pte_t *ptep;
	unsigned char type;

	/*
	 * If this is not a miss, we need to generate a fault.
	 */
	type = (unsigned char)MMU_MISSQW0_TYPE_GET(missqw0);
	if (unlikely(type)) {
		return 0;
	}

	ptep = fault_pte(mm->pgd, address);
	if (!ptep) {
		return 0;
	}

	if (unlikely(!pte_present(*ptep))) {
		return 0;
	}

	/*
	 * Assign a new ASID to the mm context before we write the entry.
	 */
	context_assign(mm);
	tlb_update_entry(MMU_MISSQW0_SRC_GET(missqw0), mm->context.asid, address, *ptep);
	return 1;
}

/*
 * do_page_fault()
 *	Handle all page faults in the system.
 *
 * The PIC thread lets the Linux thread continue here with the two words of the
 * miss queue.  Interrupts are disabled on entry and on return.
 */
asmlinkage void do_page_fault(struct pt_regs *regs, unsigned long missqw0,
			      unsigned long missqw1)
{
	unsigned long address = MMU_MISSQW1_VPN_GET(missqw1) << MMU_VPN_SHIFT;
	const struct exception_table_entry *fix;
	struct task_struct *tsk = current;
	struct mm_struct *mm = tsk->mm;
	unsigned int flags = FAULT_FLAG_DEFAULT;
	int user = user_mode(regs);
	struct vm_area_struct *vma;
	int si_code = SEGV_MAPERR;
	unsigned long acctyp;
	vm_fault_t fault;
	pgd_t *pgd;

	raw_local_irq_enable();

	/*
	 * Kernel threads and accesses to the vmalloc space, all of its page
	 * tables exist since boot.
	 */
	if (!mm || address >= TASK_SIZE)
		goto no_context;

	/*
	 * Make sure that the root page directory that the hardware used is the
	 * same as for this task.  Because of the PIC preempting cache access
	 * it is possible to get 2 writes in the tlb miss queue for the same
	 * miss.  This means that by the time we arrive here on the 2nd request,
	 * it is possible that this thread is not running the same task.
	 */
	pgd = (pgd_t *)(MMU_MISSQW0_PGD_GET(missqw0) << MMU_MISSQW0_PGD_SHIFT);
	if (mm->pgd != pgd)
		goto out;

	/*
	 * During an ASID rollover, the fault code serves as the soft tlb since
	 * the soft tlb does not know any of the Linux data structures.
	 */
	if (fault_as_soft_tlb(mm, address, missqw0, missqw1))
		goto out;

	if (faulthandler_disabled())
		goto no_context;

	if (user)
		flags |= FAULT_FLAG_USER;

	acctyp = fault_access_type(missqw0, missqw1);
	if (acctyp == VM_WRITE)
		flags |= FAULT_FLAG_WRITE;
	else if (acctyp == VM_EXEC)
		flags |= FAULT_FLAG_INSTRUCTION;

retry:
	vma = lock_mm_and_find_vma(mm, address, regs);
	if (unlikely(!vma))
		goto bad_area_nosemaphore;

	if (fault_is_priv(regs, missqw0, missqw1, pgd) ||
	    (vma->vm_flags & acctyp) != acctyp) {
		si_code = SEGV_ACCERR;
		goto bad_area;
	}

	fault = handle_mm_fault(vma, address, flags, regs);

	if (fault_signal_pending(fault, regs)) {
		if (!user)
			goto no_context;
		goto out;
	}

	/* The fault is fully completed (including releasing mmap lock) */
	if (fault & VM_FAULT_COMPLETED)
		goto out;

	if (fault & VM_FAULT_RETRY) {
		flags |= FAULT_FLAG_TRIED;
		goto retry;
	}

	mmap_read_unlock(mm);

	if (likely(!(fault & VM_FAULT_ERROR)))
		goto out;

	if (!user)
		goto no_context;

	if (fault & VM_FAULT_OOM)
		pagefault_out_of_memory();
	else if (fault & VM_FAULT_SIGSEGV)
		force_sig_fault(SIGSEGV, SEGV_MAPERR, (void __user *)address);
	else
		force_sig_fault(SIGBUS, BUS_ADRERR, (void __user *)address);
	goto out;

bad_area:
	mmap_read_unlock(mm);
bad_area_nosemaphore:
	if (user) {
		force_sig_fault(SIGSEGV, si_code, (void __user *)address);
		goto out;
	}

no_context:
	/*
	 * We are not in user mode, or there is no user space at all.  Continue
	 * with the fixup code of uaccess.h if there is one.
	 */
	if (!user) {
		fix = search_exception_tables(regs->pc);
		if (fix) {
			regs->pc = fix->fixup;
			goto out;
		}
	}
	fault_terminate(regs, missqw0, missqw1);
out:
	raw_local_irq_disable();
}

/*
 * translate_to_physical()
 *	Given an address, translate it to a physical address.
 *
 * Returns 0 if the page is not present.
 */
unsigned long translate_to_physical(unsigned long addr)
{
	pgd_t *pgd = init_mm.pgd;
	pte_t *ptep;

	if (addr >= UBICOM32_FDPIC_UNMAPPED_START)
		return addr;

	if (addr < UBICOM32_FDPIC_KERNEL_START) {
		if (!current->mm)
			return 0;
		pgd = current->mm->pgd;
	}

	ptep = fault_pte(pgd, addr);
	if (!ptep || !pte_present(*ptep))
		return 0;

	return (pte_pfn(*ptep) << PAGE_SHIFT) | (addr & ~PAGE_MASK);
}
