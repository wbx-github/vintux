// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/kernel/ptrace.c
 *   Ubicom32 architecture ptrace implementation.
 *
 * (C) Copyright 2009, Ubicom, Inc.
 * (C) 1994 by Hamish Macdonald
 * Taken from linux/kernel/ptrace.c and modified for M680x0.
 * linux/kernel/ptrace.c is by Ross Biro 1/23/92, edited by Linus Torvalds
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

#include <linux/elf.h>
#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/ptrace.h>
#include <linux/regset.h>
#include <linux/sched.h>
#include <linux/sched/task_stack.h>
#include <linux/uaccess.h>

asmlinkage void syscall_trace_enter(struct pt_regs *regs);
asmlinkage void syscall_trace_leave(struct pt_regs *regs);

/* User space knows the status flags of the user mode as CSR. */
static unsigned long ptrace_get_reg(struct task_struct *task, unsigned long off)
{
	if (off == PT_CSR)
		off = PT_UCSR;
	return *(unsigned long *)((void *)task_pt_regs(task) + off);
}

static int ptrace_put_reg(struct task_struct *task, unsigned long off,
			  unsigned long data)
{
	if (off == PT_CSR)
		off = PT_UCSR;

	/* user_mode() depends on the stack pointer */
	if (off == PT_SP && data >= TASK_SIZE)
		return -EIO;

	/* These belong to the kernel. */
	if (off == PT_FRAME_TYPE || off == PT_INT_MASK0 || off == PT_INT_MASK1 ||
	    off > PT_UCSR || off == offsetof(struct pt_regs, int_mask2) ||
	    off == offsetof(struct pt_regs, nesting_level) ||
	    off == offsetof(struct pt_regs, thread_type))
		return 0;

	*(unsigned long *)((void *)task_pt_regs(task) + off) = data;

	/* The end of a system call returns to a5. */
	if (off == PT_PC)
		task_pt_regs(task)->an[5] = data;
	return 0;
}

static int genregs_get(struct task_struct *target,
		       const struct user_regset *regset, struct membuf to)
{
	return membuf_write(&to, task_pt_regs(target), sizeof(struct pt_regs));
}

static int genregs_set(struct task_struct *target,
		       const struct user_regset *regset, unsigned int pos,
		       unsigned int count, const void *kbuf,
		       const void __user *ubuf)
{
	unsigned long data;
	int ret;

	while (count >= sizeof(data)) {
		unsigned long off = pos;

		ret = user_regset_copyin(&pos, &count, &kbuf, &ubuf, &data, off,
					 off + sizeof(data));
		if (!ret)
			ret = ptrace_put_reg(target, off, data);
		if (ret)
			return ret;
	}
	return 0;
}

static const struct user_regset ubicom32_regsets[] = {
	{
		USER_REGSET_NOTE_TYPE(PRSTATUS),
		.n		= ELF_NGREG,
		.size		= sizeof(elf_greg_t),
		.align		= sizeof(elf_greg_t),
		.regset_get	= genregs_get,
		.set		= genregs_set,
	},
};

static const struct user_regset_view user_ubicom32_view = {
	.name		= "ubicom32",
	.e_machine	= ELF_ARCH,
	.regsets	= ubicom32_regsets,
	.n		= ARRAY_SIZE(ubicom32_regsets),
};

const struct user_regset_view *task_user_regset_view(struct task_struct *task)
{
	return &user_ubicom32_view;
}

void ptrace_disable(struct task_struct *child)
{
}

long arch_ptrace(struct task_struct *child, long request,
		 unsigned long addr, unsigned long data)
{
	unsigned long __user *datap = (unsigned long __user *)data;
	unsigned long tmp;

	switch (request) {
	case PTRACE_PEEKUSR:
		if (addr & 3)
			return -EIO;
		if (addr < sizeof(struct pt_regs))
			tmp = ptrace_get_reg(child, addr);
		else if (addr == PT_TEXT_ADDR)
			tmp = child->mm->start_code;
		else if (addr == PT_TEXT_END_ADDR)
			tmp = child->mm->end_code;
		else if (addr == PT_DATA_ADDR)
			tmp = child->mm->start_data;
		else if (addr == PT_EXEC_FDPIC_LOADMAP)
			tmp = child->mm->context.exec_fdpic_loadmap;
		else if (addr == PT_INTERP_FDPIC_LOADMAP)
			tmp = child->mm->context.interp_fdpic_loadmap;
		else
			return -EIO;
		return put_user(tmp, datap);

	case PTRACE_POKEUSR:
		if (addr & 3 || addr >= sizeof(struct pt_regs))
			return -EIO;
		return ptrace_put_reg(child, addr, data);

	case PTRACE_GETREGS:
		return copy_regset_to_user(child, &user_ubicom32_view, 0, 0,
					   sizeof(struct pt_regs), datap);

	case PTRACE_SETREGS:
		return copy_regset_from_user(child, &user_ubicom32_view, 0, 0,
					     sizeof(struct pt_regs), datap);

	default:
		return ptrace_request(child, request, addr, data);
	}
}

/*
 * syscall_trace_enter()
 *	Stop at the entry of a system call, the tracer can skip it with an
 *	invalid number.
 */
asmlinkage void syscall_trace_enter(struct pt_regs *regs)
{
	if (ptrace_report_syscall_entry(regs))
		regs->dn[8] = -1;
}

asmlinkage void syscall_trace_leave(struct pt_regs *regs)
{
	ptrace_report_syscall_exit(regs, 0);
}
