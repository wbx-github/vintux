// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/kernel/process.c
 *   Ubicom32 architecture-dependent process handling.
 *
 * (C) Copyright 2009, Ubicom, Inc.
 * Copyright (C) 1995  Hamish Macdonald
 *
 * 68060 fixes by Jesper Skov
 *
 * uClinux changes
 * Copyright (C) 2000-2002, David McCullough <davidm@snapgear.com>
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

/*
 * This file handles the architecture-dependent parts of process handling..
 */

#include <linux/cpu.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/uaccess.h>
#include <linux/ptrace.h>
#include <linux/sched.h>
#include <linux/sched/debug.h>
#include <linux/sched/task.h>
#include <linux/sched/task_stack.h>
#include <linux/syscalls.h>
#include <linux/uaccess.h>

#include <asm/processor.h>
#include <asm/syscalls.h>
#include <asm/thread.h>

#define DUMP_RANGE_REGISTER(REG, IDX)  do {				\
	unsigned int en, uen, lo, hi;					\
	UBICOM32_GET_RANGE_REGISTER(REG, IDX, lo, hi, en, uen);		\
	printk(KERN_NOTICE REG"Range"IDX": en(kern-user):%04x-%04x, range: %08x-%08x\n", \
	       (unsigned int)en,					\
	       (unsigned int)uen,					\
	       (unsigned int)lo,					\
	       (unsigned int)hi);					\
	} while(0)

asmlinkage void ret_from_fork(void);
asmlinkage void ret_from_kernel_thread(void);

/* do_IRQ() looks for these labels */
extern char __ubicom32_idle_start[], __ubicom32_idle_end[];

/*
 * arch_cpu_idle()
 *	Wait for the next interrupt, called with interrupts off.
 *
 * An interrupt that arrives after interrupts were enabled but before the
 * suspend instruction must not be missed, do_IRQ() returns behind the suspend
 * instruction in this case.
 */
void noinline arch_cpu_idle(void)
{
	asm volatile (
	"	.global	__ubicom32_idle_start			\n\t"
	"	.global	__ubicom32_idle_end			\n\t"
	"__ubicom32_idle_start:					\n\t"
	"	tbclr	scratchpad1, scratchpad1		\n\t"
	"	move.4	int_set0, %[soft_mask]			\n\t"
	"	suspend						\n\t"
	"__ubicom32_idle_end:					\n\t"
	"	tbset	scratchpad1, scratchpad1		\n\t"
		:
		: [soft_mask] "d" (pic_soft_irq_mask)
		: "cc", "memory"
	);
}

/*
 * show_regs()
 *	Print out all of the registers.
 */
void show_regs(struct pt_regs *regs)
{
	unsigned int i;

	show_regs_print_info(KERN_DEFAULT);

	printk(KERN_NOTICE "regs: %p, tid: %d\n",
		(void *)regs,
		thread_get_self());

	printk(KERN_NOTICE "pc: %08x, previous_pc: %08x\n\n",
		(unsigned int)regs->pc,
		(unsigned int)regs->previous_pc);

	printk(KERN_NOTICE "Data registers\n");
	for (i = 0; i < 16; i++) {
		printk(KERN_CONT "D%02d: %08x, ", i, (unsigned int)regs->dn[i]);
		if ((i % 4) == 3) {
			printk(KERN_CONT "\n");
		}
	}
	printk(KERN_CONT "\n");

	printk(KERN_NOTICE "Address registers\n");
	for (i = 0; i < 8; i++) {
		printk(KERN_CONT "A%02d: %08x, ", i, (unsigned int)regs->an[i]);
		if ((i % 4) == 3) {
			printk(KERN_CONT "\n");
		}
	}
	printk(KERN_CONT "\n");

	printk(KERN_NOTICE "acc0: %08x-%08x, acc1: %08x-%08x\n",
		(unsigned int)regs->acc0[1],
		(unsigned int)regs->acc0[0],
		(unsigned int)regs->acc1[1],
		(unsigned int)regs->acc1[0]);

	printk(KERN_NOTICE "mac_rc16: %08x, source3: %08x\n",
		(unsigned int)regs->mac_rc16,
		(unsigned int)regs->source3);

	printk(KERN_NOTICE "inst_cnt: %08x, csr: %08x\n",
		(unsigned int)regs->inst_cnt,
		(unsigned int)regs->csr);

	printk(KERN_NOTICE "ucsr: %08x\n",
		(unsigned int)regs->ucsr);

	printk(KERN_NOTICE "int_mask0: %08x, int_mask1: %08x, int_mask2: %08x\n",
	        (unsigned int)regs->int_mask0,
	        (unsigned int)regs->int_mask1,
		(unsigned int)regs->int_mask2);

	printk(KERN_NOTICE "pgd: %08x, asids: %08x, mask: %08x, cmp: %08x\n",
	       (unsigned int)regs->pgd,
	       (unsigned int)regs->asids,
	       (unsigned int)regs->asid_mask,
	       (unsigned int)regs->asid_cmp);
	printk(KERN_NOTICE "frame_type: %d, nesting_level: %d, thread_type %d\n\n",
		(int)regs->frame_type,
		(int)regs->nesting_level,
		(int)regs->thread_type);

	/*
	 * Dump global range registers
	 */
	printk(KERN_NOTICE "Global Range Registers\n");
	DUMP_RANGE_REGISTER("I", "0");
	DUMP_RANGE_REGISTER("I", "1");
	DUMP_RANGE_REGISTER("I", "2");
	DUMP_RANGE_REGISTER("I", "3");
	DUMP_RANGE_REGISTER("D", "0");
	DUMP_RANGE_REGISTER("D", "1");
	DUMP_RANGE_REGISTER("D", "2");
	DUMP_RANGE_REGISTER("D", "3");
	DUMP_RANGE_REGISTER("D", "4");
	DUMP_RANGE_REGISTER("D", "5");
	printk(KERN_NOTICE "\n");
}

/*
 * start_thread()
 *	Set the registers for the first instruction of a new program.
 */
void start_thread(struct pt_regs *regs, unsigned long pc, unsigned long sp)
{
	regs->pc = pc & ~3;
	regs->an[5] = pc & ~3;
	regs->an[7] = sp;
	regs->csr = 1 << UBICOM32_CSR_PREV_PRIV_BIT;
	regs->ucsr = 0;
	regs->nesting_level = -1;
	regs->frame_type = UBICOM32_FRAME_TYPE_NEW_THREAD;
	regs->thread_type = NORMAL_THREAD;
}

void flush_thread(void)
{
}

/*
 * sys_ubicom32_vfork()
 *	Create a child that shares the memory of the parent.
 *
 * The C library stores its return address on the stack.  The child would
 * overwrite it, so return directly to the caller of vfork().
 */
asmlinkage long sys_ubicom32_vfork(void)
{
	struct pt_regs *regs = current_pt_regs();
	unsigned long old_sp = regs->an[7];
	unsigned long old_a5 = regs->an[5];
	unsigned long return_address;
	struct kernel_clone_args args = {
		.flags		= CLONE_VFORK | CLONE_VM,
		.exit_signal	= SIGCHLD,
	};
	long ret;

	if (get_user(return_address, (unsigned long __user *)old_sp)) {
		force_sig(SIGSEGV);
		return 0;
	}

	regs->an[5] = return_address;
	regs->pc = return_address;
	regs->an[7] += 4;

	ret = kernel_clone(&args);

	/* The C library handles the error itself. */
	if (IS_ERR_VALUE(ret)) {
		regs->an[5] = old_a5;
		regs->pc = old_a5;
		regs->an[7] = old_sp;
	}
	return ret;
}

int copy_thread(struct task_struct *p, const struct kernel_clone_args *args)
{
	struct pt_regs *childregs = task_pt_regs(p);

	memset(&p->thread, 0, sizeof(p->thread));
	p->thread.sp = (unsigned long)childregs;

	if (unlikely(args->fn)) {
		memset(childregs, 0, sizeof(*childregs));
		childregs->thread_type = KERNEL_THREAD;
		p->thread.a5 = (unsigned long)ret_from_kernel_thread;
		p->thread.d10 = (unsigned long)args->fn;
		p->thread.d11 = (unsigned long)args->fn_arg;
		return 0;
	}

	*childregs = *current_pt_regs();
	childregs->dn[0] = 0;
	if (args->stack)
		childregs->an[7] = args->stack;
	if (args->flags & CLONE_SETTLS)
		childregs->dn[14] = args->tls;
	p->thread.a5 = (unsigned long)ret_from_fork;
	return 0;
}

unsigned long __get_wchan(struct task_struct *p)
{
	return p->thread.a5;
}
