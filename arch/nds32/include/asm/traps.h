/* SPDX-License-Identifier: GPL-2.0 */

#ifndef _ASM_NDS32_TRAPS_H
#define _ASM_NDS32_TRAPS_H

#include <linux/linkage.h>

struct mm_struct;
struct pt_regs;

/* called from C */
void die(const char *str, struct pt_regs *regs, int err);
void die_if_kernel(const char *str, struct pt_regs *regs, int err);
void dump_mem(const char *lvl, unsigned long bottom, unsigned long top);
void show_pte(struct mm_struct *mm, unsigned long addr);
void setup_mm_for_reboot(char mode);
int do_unaligned_access(unsigned long addr, struct pt_regs *regs);
extern int unalign_access_mode;

/* called from the exception entry code */
void do_page_fault(unsigned long entry, unsigned long addr,
		   unsigned int error_code, struct pt_regs *regs);
void do_debug_trap(unsigned long entry, unsigned long addr,
		   unsigned long type, struct pt_regs *regs);
void do_dispatch_tlb_misc(unsigned long entry, unsigned long addr,
			  unsigned long type, struct pt_regs *regs);
void do_dispatch_general(unsigned long entry, unsigned long addr,
			 unsigned long itype, struct pt_regs *regs,
			 unsigned long oipc);
void do_revinsn(struct pt_regs *regs);
void unhandled_interruption(struct pt_regs *regs);
void unhandled_exceptions(unsigned long entry, unsigned long addr,
			  unsigned long type, struct pt_regs *regs);
int bad_syscall(int n, struct pt_regs *regs);
asmlinkage void asm_do_IRQ(struct pt_regs *regs);
asmlinkage long do_rt_sigreturn(struct pt_regs *regs);
asmlinkage void do_notify_resume(struct pt_regs *regs,
				 unsigned int thread_flags);
asmlinkage int syscall_trace_enter(struct pt_regs *regs);
asmlinkage void syscall_trace_leave(struct pt_regs *regs);

#endif /* _ASM_NDS32_TRAPS_H */
