// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * (C) Copyright 2007
 *     Theobroma Systems <www.theobroma-systems.com>
 */

#include <linux/elf.h>
#include <linux/ptrace.h>
#include <linux/regset.h>
#include <linux/sched.h>
#include <linux/sched/task_stack.h>
#include <linux/uaccess.h>

static int genregs_get(struct task_struct *target,
		       const struct user_regset *regset, struct membuf to)
{
	return membuf_write(&to, &task_pt_regs(target)->user_regs,
			    sizeof(struct user_pt_regs));
}

static int genregs_set(struct task_struct *target,
		       const struct user_regset *regset,
		       unsigned int pos, unsigned int count,
		       const void *kbuf, const void __user *ubuf)
{
	struct pt_regs *regs = task_pt_regs(target);
	struct user_pt_regs new = regs->user_regs;
	int ret;

	ret = user_regset_copyin(&pos, &count, &kbuf, &ubuf, &new, 0, -1);
	if (ret)
		return ret;

	new.r0 = 0;
	new.pt_mode = PT_MODE_USER;
	regs->user_regs = new;
	return 0;
}

enum lm32_regset {
	REGSET_GENERAL,
};

static const struct user_regset lm32_regsets[] = {
	[REGSET_GENERAL] = {
		USER_REGSET_NOTE_TYPE(PRSTATUS),
		.n		= ELF_NGREG,
		.size		= sizeof(elf_greg_t),
		.align		= sizeof(elf_greg_t),
		.regset_get	= genregs_get,
		.set		= genregs_set,
	},
};

static const struct user_regset_view user_lm32_view = {
	.name		= "lm32",
	.e_machine	= ELF_ARCH,
	.regsets	= lm32_regsets,
	.n		= ARRAY_SIZE(lm32_regsets),
};

const struct user_regset_view *task_user_regset_view(struct task_struct *task)
{
	return &user_lm32_view;
}

void ptrace_disable(struct task_struct *child)
{
	/* nothing to do - we have no single step */
}

/* addr is the number of the register, not an offset */
static int ptrace_peekusr(struct task_struct *child, unsigned long addr,
			  unsigned long __user *data)
{
	unsigned long val;

	switch (addr) {
	case 0 ... 31:
		val = ((unsigned long *)&task_pt_regs(child)->user_regs)[addr];
		break;
	case PT_TEXT_ADDR:
		val = child->mm->start_code;
		break;
	case PT_TEXT_END_ADDR:
		val = child->mm->end_code;
		break;
	case PT_DATA_ADDR:
		val = child->mm->start_data;
		break;
	default:
		return -EIO;
	}
	return put_user(val, data);
}

long arch_ptrace(struct task_struct *child, long request, unsigned long addr,
		 unsigned long data)
{
	void __user *datap = (void __user *)data;

	switch (request) {
	case PTRACE_PEEKUSR:
		return ptrace_peekusr(child, addr, datap);
	case PTRACE_POKEUSR:
		if (addr < 1 || addr > 31)
			return -EIO;
		((unsigned long *)&task_pt_regs(child)->user_regs)[addr] = data;
		return 0;
	case PTRACE_GETREGS:
		return copy_regset_to_user(child, &user_lm32_view,
					   REGSET_GENERAL, 0,
					   sizeof(struct user_pt_regs), datap);
	case PTRACE_SETREGS:
		return copy_regset_from_user(child, &user_lm32_view,
					     REGSET_GENERAL, 0,
					     sizeof(struct user_pt_regs), datap);
	default:
		return ptrace_request(child, request, addr, data);
	}
}
