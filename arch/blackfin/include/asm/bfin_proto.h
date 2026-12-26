/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Prototypes of functions that are called from assembly code, or that do not
 * belong to any other header
 */

#ifndef _ASM_BLACKFIN_BFIN_PROTO_H
#define _ASM_BLACKFIN_BFIN_PROTO_H

#include <linux/linkage.h>
#include <linux/types.h>

struct pt_regs;

/* mach-common/head.S */
asmlinkage void bfin_relocate_l1_mem(void);
asmlinkage void bfin_relocate_xip_data(void);
asmlinkage void init_early_exception_vectors(void);
asmlinkage void init_clocks(void);
asmlinkage void init_pda(void);
void cmdline_init(const char *r0);

/* mach-common/entry.S and interrupt.S */
asmlinkage int cplb_hdr(int seqstat, struct pt_regs *regs);
asmlinkage void do_nmi(struct pt_regs *fp);
asmlinkage void do_notify_resume(struct pt_regs *regs);
asmlinkage void early_trap_c(struct pt_regs *fp, void *retaddr);
asmlinkage void finish_atomic_sections(struct pt_regs *regs);
asmlinkage int syscall_trace_enter(struct pt_regs *regs);
asmlinkage void syscall_trace_leave(struct pt_regs *regs);
void do_irq(int vec, struct pt_regs *fp);

/* syscalls */
asmlinkage int bfin_clone(unsigned long clone_flags, unsigned long newsp);
asmlinkage int sys_bfin_spinlock(int *p);
asmlinkage void *sys_dma_memcpy(void *dest, const void *src, size_t len);
asmlinkage int sys_rt_sigreturn(void);
asmlinkage void *sys_sram_alloc(size_t size, unsigned long flags);
asmlinkage int sys_sram_free(const void *addr);

/* kernel/cplb-*mpu */
void generate_cplb_tables(void);
void generate_cplb_tables_all(void);
void generate_cplb_tables_cpu(unsigned int cpu);
void panic_cplb_error(int cplb_panic, struct pt_regs *fp);

void bfin_cache_init(void);

/* mm/sram-alloc.c, for the stack in L1 */
void *l1sram_alloc_max(size_t *psize);
int l1sram_free(const void *addr);

#endif
