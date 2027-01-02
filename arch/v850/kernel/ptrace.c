// SPDX-License-Identifier: GPL-2.0
/*
 * `ptrace' system call
 *
 *  Copyright (C) 2002,03,04  NEC Electronics Corporation
 *  Copyright (C) 2002,03,04  Miles Bader <miles@gnu.org>
 */

#include <linux/audit.h>
#include <linux/elf.h>
#include <linux/mm.h>
#include <linux/ptrace.h>
#include <linux/regset.h>
#include <linux/sched/task_stack.h>
#include <linux/uaccess.h>

#include <asm/syscall.h>
#include <asm/traps.h>

static void put_regs(struct pt_regs *regs, struct pt_regs *new)
{
	/* user space can't decide about these */
	new->psw = (regs->psw & ~PSW_FLAGS) | (new->psw & PSW_FLAGS);
	new->ctpsw &= PSW_FLAGS;
	new->kernel_mode = regs->kernel_mode;
	*regs = *new;
}

static int genregs_get(struct task_struct *target,
		       const struct user_regset *regset, struct membuf to)
{
	return membuf_write(&to, task_pt_regs(target), sizeof(struct pt_regs));
}

static int genregs_set(struct task_struct *target,
		       const struct user_regset *regset,
		       unsigned int pos, unsigned int count,
		       const void *kbuf, const void __user *ubuf)
{
	struct pt_regs *regs = task_pt_regs(target);
	struct pt_regs new = *regs;
	int ret;

	ret = user_regset_copyin(&pos, &count, &kbuf, &ubuf, &new, 0,
				 sizeof(new));
	if (!ret)
		put_regs(regs, &new);
	return ret;
}

static const struct user_regset v850_regsets[] = {
	{
		USER_REGSET_NOTE_TYPE(PRSTATUS),
		.n		= ELF_NGREG,
		.size		= sizeof(elf_greg_t),
		.align		= sizeof(elf_greg_t),
		.regset_get	= genregs_get,
		.set		= genregs_set,
	},
};

static const struct user_regset_view user_v850_view = {
	.name		= "v850",
	.e_machine	= ELF_ARCH,
	.regsets	= v850_regsets,
	.n		= ARRAY_SIZE(v850_regsets),
};

const struct user_regset_view *task_user_regset_view(struct task_struct *task)
{
	return &user_v850_view;
}

void ptrace_disable(struct task_struct *child)
{
}

static int peek_user(struct task_struct *child, unsigned long addr,
		     unsigned long __user *data)
{
	unsigned long val;

	/* Special requests that don't correspond to offsets in pt_regs. */
	if (addr == PT_TEXT_ADDR)
		val = child->mm->start_code;
	else if (addr == PT_DATA_ADDR)
		val = child->mm->start_data;
	else if (addr == PT_TEXT_LEN)
		val = child->mm->end_code - child->mm->start_code;
	else if (addr < PT_SIZE && !(addr & 3))
		val = *(unsigned long *)((void *)task_pt_regs(child) + addr);
	else
		return -EIO;

	return put_user(val, data);
}

static int poke_user(struct task_struct *child, unsigned long addr,
		     unsigned long data)
{
	struct pt_regs *regs = task_pt_regs(child);
	struct pt_regs new = *regs;

	if (addr >= PT_SIZE || (addr & 3))
		return -EIO;

	*(unsigned long *)((void *)&new + addr) = data;
	put_regs(regs, &new);
	return 0;
}

long arch_ptrace(struct task_struct *child, long request,
		 unsigned long addr, unsigned long data)
{
	switch (request) {
	case PTRACE_PEEKUSR:
		return peek_user(child, addr, (unsigned long __user *)data);
	case PTRACE_POKEUSR:
		return poke_user(child, addr, data);
	default:
		return ptrace_request(child, request, addr, data);
	}
}

/* Returns the number of the system call, or -1 to skip it. */
asmlinkage long do_syscall_trace_enter(struct pt_regs *regs)
{
	if (test_thread_flag(TIF_SYSCALL_TRACE) &&
	    ptrace_report_syscall_entry(regs))
		return -1;

	audit_syscall_entry(PT_REGS_SYSCALL(regs),
			    regs->gpr[GPR_ARG0], regs->gpr[GPR_ARG1],
			    regs->gpr[GPR_ARG2], regs->gpr[GPR_ARG3]);

	return PT_REGS_SYSCALL(regs);
}

asmlinkage void do_syscall_trace_leave(struct pt_regs *regs)
{
	audit_syscall_exit(regs);

	if (test_thread_flag(TIF_SYSCALL_TRACE))
		ptrace_report_syscall_exit(regs, 0);
}
