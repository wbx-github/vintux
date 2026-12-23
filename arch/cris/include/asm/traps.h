/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_CRIS_TRAPS_H
#define _ASM_CRIS_TRAPS_H

#include <linux/linkage.h>

struct pt_regs;
struct task_struct;
struct thread_info;

/* C entry points called from entry.S and mmu.S, and what they share */
asmlinkage void do_page_fault(unsigned long address, struct pt_regs *regs,
			      int protection, int writeaccess);
asmlinkage void do_IRQ(int irq, struct pt_regs *regs);
void do_work_pending(int syscall, struct pt_regs *regs,
		     unsigned int thread_flags);
void do_signal(int canrestart, struct pt_regs *regs);
void watchdog_bite_hook(struct pt_regs *regs);
void weird_irq(void);

int find_fixup_code(struct pt_regs *regs);
void show_registers(struct pt_regs *regs);
void die_if_kernel(const char *str, struct pt_regs *regs, long err);
void set_nmi_handler(void (*handler)(struct pt_regs *));
extern void (*nmi_handler)(struct pt_regs *);
asmlinkage void handle_nmi(struct pt_regs *regs);
void arch_enable_nmi(void);
void hard_reset_now(void);

void stop_watchdog(void);
void reset_watchdog(void);

void init_etrax_debug(void);
void show_etrax_copyright(void);
void cris_mmu_init(void);

extern unsigned long cris_signal_return_page;

struct seq_file;
int show_cpuinfo(struct seq_file *m, void *v);

long get_reg(struct task_struct *task, unsigned int regno);
int put_reg(struct task_struct *task, unsigned int regno, unsigned long data);

asmlinkage int sys_set_thread_area(unsigned long tls);
asmlinkage unsigned long sys_get_thread_area(void);
asmlinkage int sys_sigreturn(void);
asmlinkage int sys_rt_sigreturn(void);
asmlinkage long sys_mmap2(unsigned long addr, unsigned long len,
			  unsigned long prot, unsigned long flags,
			  unsigned long fd, unsigned long pgoff);

#ifdef CONFIG_ETRAX_ARCH_V32
void block_irq(int irq, int cpu);
void unblock_irq(int irq, int cpu);
void crisv32_do_IRQ(int irq, int block, struct pt_regs *regs);
void crisv32_do_multiple(struct pt_regs *regs);
void handle_watchdog_bite(struct pt_regs *regs);
void do_BUG(char *file, unsigned int line);
void fixup_BUG(struct pt_regs *regs);
void ugdb_trap_user(struct thread_info *ti, int sig);
void keep_debug_flags(unsigned long oldccs, unsigned long oldspc,
		      struct pt_regs *regs);
void deconfigure_bp(long pid);
#endif

#ifdef CONFIG_ETRAX_ARCH_V10
int etrax_gpio_wake_up_check(void); /* drivers/gpio.c */
asmlinkage void do_multiple_IRQ(struct pt_regs *regs);
asmlinkage void handle_mmu_bus_fault(struct pt_regs *regs);
#endif

#ifdef CONFIG_DEBUG_BUGVERBOSE
void handle_BUG(struct pt_regs *regs);
#else
#define handle_BUG(regs) do { } while (0)
#endif

#endif /* _ASM_CRIS_TRAPS_H */
