// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/kernel/signal.c
 *   Ubicom32 architecture signal handling implementation.
 *
 * (C) Copyright 2009, Ubicom, Inc.
 * Copyright (C) 1991, 1992  Linus Torvalds
 * Linux/m68k support by Hamish Macdonald
 * 68060 fixes by Jesper Skov
 * 1997-12-01  Modified for POSIX.1b signals by Andreas Schwab
 * mathemu support by Roman Zippel
 * ++roman (07/09/96): implemented signal stacks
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
 *
 * mathemu support by Roman Zippel
 *  (Note: fpstate in the signal context is completely ignored for the emulator
 *         and the internal floating point format is put on stack)
 *
 * ++roman (07/09/96): implemented signal stacks (specially for tosemu on
 * Atari :-) Current limitation: Only one sigstack can be active at one time.
 * If a second signal with SA_ONSTACK set arrives while working on a sigstack,
 * SA_ONSTACK is ignored. This behaviour avoids lots of trouble with nested
 * signal handlers!
 */

#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/personality.h>
#include <linux/resume_user_mode.h>
#include <linux/sched.h>
#include <linux/sched/task_stack.h>
#include <linux/signal.h>
#include <linux/syscalls.h>
#include <linux/uaccess.h>
#include <linux/unistd.h>

#include <asm/cacheflush.h>
#include <asm/ucontext.h>
#include <asm/thread.h>

asmlinkage void signal_trampoline(void);
asmlinkage long do_rt_sigreturn(struct pt_regs *regs);
asmlinkage void exit_to_user_mode_prepare(struct pt_regs *regs);

/* FDPIC: a function pointer is the address of such a descriptor */
struct fdpic_func_descriptor {
	unsigned long	text;
	unsigned long	GOT;
};

/*
 * signal_trampoline() is copied to sig_tramp and expects the first two members
 * at the stack pointer.
 */
struct rt_sigframe {
	unsigned long syscall_number;		/* rt_sigreturn */
	unsigned long restore_all_regs;
	unsigned long sig_tramp[6];
	struct ucontext uc;
	siginfo_t info;
	int sig;
	void *pretcode;
};

/* Bits 8 to 19 of the CSR select the registers of another hardware thread. */
#define CSR_FORBIDDEN	(0x000fff00 | (1 << UBICOM32_CSR_PRIV_BIT))

asmlinkage long do_rt_sigreturn(struct pt_regs *regs)
{
	struct rt_sigframe __user *frame;
	struct pt_regs new;
	sigset_t set;

	/* Always make any pending restarted system calls return -EINTR */
	current->restart_block.fn = do_no_restart_syscall;

	frame = (struct rt_sigframe __user *)regs->an[7];
	if (!access_ok(frame, sizeof(*frame)))
		goto badframe;
	if (__copy_from_user(&set, &frame->uc.uc_sigmask, sizeof(set)))
		goto badframe;
	if (__copy_from_user(&new, &frame->uc.uc_mcontext.sc_regs, sizeof(new)))
		goto badframe;

	/* user_mode() depends on the stack pointer */
	if (new.an[7] >= TASK_SIZE)
		goto badframe;

	/* Don't let user space change what belongs to the kernel. */
	new.csr = (new.csr & ~CSR_FORBIDDEN) | (1 << UBICOM32_CSR_PREV_PRIV_BIT);
	new.int_mask0 = 0;
	new.int_mask1 = 0;
	new.int_mask2 = 0;
	new.nesting_level = regs->nesting_level;
	new.thread_type = NORMAL_THREAD;
	new.frame_type = UBICOM32_FRAME_TYPE_INVALID;

	set_current_blocked(&set);
	if (restore_altstack(&frame->uc.uc_stack))
		goto badframe;

	*regs = new;
	return regs->dn[0];

badframe:
	force_sig(SIGSEGV);
	return 0;
}

static int setup_rt_frame(struct ksignal *ksig, sigset_t *set,
			  struct pt_regs *regs)
{
	struct rt_sigframe __user *frame;
	unsigned long handler = (unsigned long)ksig->ka.sa.sa_handler;
	unsigned long text, got;
	int restore_all, err = 0;

	frame = (struct rt_sigframe __user *)
		((sigsp(regs->an[7], ksig) - sizeof(*frame)) & ~7UL);
	if (!access_ok(frame, sizeof(*frame)))
		return -EFAULT;

	restore_all = regs->frame_type == UBICOM32_FRAME_TYPE_TRAP ||
		      regs->frame_type == UBICOM32_FRAME_TYPE_INTERRUPT ||
		      regs->frame_type == UBICOM32_FRAME_TYPE_PAGE_FAULT;

	err |= __put_user(ksig->sig, &frame->sig);
	err |= copy_siginfo_to_user(&frame->info, &ksig->info);

	err |= __put_user(0, &frame->uc.uc_flags);
	err |= __put_user(NULL, &frame->uc.uc_link);
	err |= __save_altstack(&frame->uc.uc_stack, regs->an[7]);
	err |= __copy_to_user(&frame->uc.uc_mcontext.sc_regs, regs,
			      sizeof(struct pt_regs));
	err |= __copy_to_user(&frame->uc.uc_sigmask, set, sizeof(*set));

	err |= __put_user(__NR_rt_sigreturn, &frame->syscall_number);
	err |= __put_user(restore_all, &frame->restore_all_regs);
	err |= __copy_to_user(frame->sig_tramp, signal_trampoline,
			      sizeof(frame->sig_tramp));

	if (current->personality & FDPIC_FUNCPTRS) {
		struct fdpic_func_descriptor __user *funcptr =
			(struct fdpic_func_descriptor __user *)handler;

		err |= get_user(text, &funcptr->text);
		err |= get_user(got, &funcptr->GOT);
	} else {
		text = handler;
		got = 0;
	}
	if (err)
		return -EFAULT;

	flush_icache_range((unsigned long)&frame->sig_tramp[0],
			   (unsigned long)&frame->sig_tramp[6]);

	regs->an[7] = (unsigned long)frame;
	regs->pc = (unsigned long)frame->sig_tramp;
	regs->an[5] = (unsigned long)frame->sig_tramp;
	regs->dn[0] = ksig->sig;
	regs->dn[1] = (unsigned long)&frame->info;
	regs->dn[2] = (unsigned long)&frame->uc;
	regs->dn[3] = text;
	regs->an[0] = got;
	if (current->personality & FDPIC_FUNCPTRS)
		regs->an[3] = handler;

	regs->frame_type = UBICOM32_FRAME_TYPE_SIGTRAMP;
	return 0;
}

/*
 * The syscall instruction has 4 bytes, execute it again.  d8 is only restored
 * from the pt_regs.
 */
static void restart_syscall_insn(struct pt_regs *regs)
{
	regs->dn[0] = regs->original_dn_0;
	regs->pc -= 4;
	regs->an[5] -= 4;
}

static void do_signal(struct pt_regs *regs)
{
	bool in_syscall = regs->frame_type == UBICOM32_FRAME_TYPE_SYSCALL;
	struct ksignal ksig;

	if (get_signal(&ksig)) {
		if (in_syscall) {
			switch ((long)regs->dn[0]) {
			case -ERESTART_RESTARTBLOCK:
			case -ERESTARTNOHAND:
				regs->dn[0] = -EINTR;
				break;
			case -ERESTARTSYS:
				if (!(ksig.ka.sa.sa_flags & SA_RESTART)) {
					regs->dn[0] = -EINTR;
					break;
				}
				fallthrough;
			case -ERESTARTNOINTR:
				restart_syscall_insn(regs);
				break;
			}
		}
		rseq_signal_deliver(&ksig, regs);
		signal_setup_done(setup_rt_frame(&ksig, sigmask_to_save(), regs),
				  &ksig, 0);
		return;
	}

	if (in_syscall) {
		switch ((long)regs->dn[0]) {
		case -ERESTART_RESTARTBLOCK:
			restart_syscall_insn(regs);
			regs->dn[8] = __NR_restart_syscall;
			break;
		case -ERESTARTNOHAND:
		case -ERESTARTSYS:
		case -ERESTARTNOINTR:
			restart_syscall_insn(regs);
			break;
		}
	}
	/* Do not restart again if there is more work. */
	if (in_syscall)
		regs->frame_type = UBICOM32_FRAME_TYPE_INVALID;

	/* If there's no signal to deliver, just put the saved sigmask back. */
	restore_saved_sigmask();
}

/*
 * exit_to_user_mode_prepare()
 *	Do the pending work before a return to user mode.
 *
 * Returns with interrupts disabled, so that new work can not be missed.
 */
asmlinkage void exit_to_user_mode_prepare(struct pt_regs *regs)
{
	unsigned long flags;

	local_irq_disable();
	while ((flags = read_thread_flags()) & _TIF_WORK_MASK) {
		local_irq_enable();

		if (flags & _TIF_NEED_RESCHED)
			schedule();

		if (flags & (_TIF_SIGPENDING | _TIF_NOTIFY_SIGNAL))
			do_signal(regs);

		if (flags & _TIF_NOTIFY_RESUME)
			resume_user_mode_work(regs);

		local_irq_disable();
	}
}
