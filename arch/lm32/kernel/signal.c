// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * (C) Copyright 2007
 *     Theobroma Systems <www.theobroma-systems.com>
 *
 * Based on
 *  arch/v850/kernel/signal.c
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 *  Copyright (C) 1999,2000,2002  Niibe Yutaka & Kaz Kojima
 *  Copyright (C) 1991,1992  Linus Torvalds
 */

#include <linux/entry-common.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/linkage.h>
#include <linux/ptrace.h>
#include <linux/sched.h>
#include <linux/signal.h>
#include <linux/syscalls.h>
#include <linux/uaccess.h>

#include <asm/cacheflush.h>
#include <asm/syscalls.h>
#include <asm/ucontext.h>

/* C libraries and unwinders know this layout, do not change it */
struct rt_sigframe {
	struct siginfo info;
	struct ucontext uc;
	unsigned long tramp[2];	/* signal trampoline */
};

asmlinkage long sys_rt_sigreturn(void)
{
	struct pt_regs *regs = current_pt_regs();
	struct rt_sigframe __user *frame;
	struct user_pt_regs user_regs;
	sigset_t set;

	/* Always make any pending restarted system calls return -EINTR */
	current->restart_block.fn = do_no_restart_syscall;

	frame = (struct rt_sigframe __user *)(regs->sp + 4);

	if ((unsigned long)frame & 3)
		goto badframe;
	if (!access_ok(frame, sizeof(*frame)))
		goto badframe;
	if (__copy_from_user(&set, &frame->uc.uc_sigmask, sizeof(set)))
		goto badframe;
	if (__copy_from_user(&user_regs, &frame->uc.uc_mcontext.regs,
			     sizeof(user_regs)))
		goto badframe;

	set_current_blocked(&set);

	user_regs.pt_mode = PT_MODE_USER;
	regs->user_regs = user_regs;
	regs->syscallno = NO_SYSCALL;	/* no restart of the old system call */

	if (restore_altstack(&frame->uc.uc_stack))
		goto badframe;

	return regs->r1;

badframe:
	force_sig(SIGSEGV);
	return 0;
}

static void __user *get_sigframe(struct ksignal *ksig, struct pt_regs *regs,
				 size_t frame_size)
{
	return (void __user *)((sigsp(regs->sp, ksig) - frame_size) & -8UL);
}

static int setup_rt_frame(struct ksignal *ksig, sigset_t *set,
			  struct pt_regs *regs)
{
	struct rt_sigframe __user *frame;
	unsigned long tramp;
	int err = 0;

	frame = get_sigframe(ksig, regs, sizeof(*frame));

	if (!access_ok((void __user *)((unsigned long)frame - 4),
		       sizeof(*frame) + 4))
		return -EFAULT;

	err |= copy_siginfo_to_user(&frame->info, &ksig->info);

	err |= __put_user(0, &frame->uc.uc_flags);
	err |= __put_user(NULL, &frame->uc.uc_link);
	err |= __save_altstack(&frame->uc.uc_stack, regs->sp);
	err |= __copy_to_user(&frame->uc.uc_mcontext.regs, &regs->user_regs,
			      sizeof(regs->user_regs));
	err |= __put_user(set->sig[0], &frame->uc.uc_mcontext.oldmask);
	err |= __copy_to_user(&frame->uc.uc_sigmask, set, sizeof(*set));

	/* mvi r8, __NR_rt_sigreturn */
	err |= __put_user(0x34080000 | __NR_rt_sigreturn, &frame->tramp[0]);
	/* scall */
	err |= __put_user(0xac000007, &frame->tramp[1]);
	if (err)
		return -EFAULT;

	tramp = (unsigned long)&frame->tramp[0];
	flush_icache_range(tramp, tramp + sizeof(frame->tramp));

	regs->ea = (unsigned long)ksig->ka.sa.sa_handler;
	regs->ra = tramp;
	/* sp points to a free word */
	regs->sp = (unsigned long)frame - 4;
	regs->r1 = ksig->sig;
	regs->r2 = (unsigned long)&frame->info;
	regs->r3 = (unsigned long)&frame->uc;

	return 0;
}

static void handle_signal(struct ksignal *ksig, struct pt_regs *regs)
{
	int ret;

	rseq_signal_deliver(ksig, regs);

	ret = setup_rt_frame(ksig, sigmask_to_save(), regs);

	signal_setup_done(ret, ksig, 0);
}

/* called by the generic entry code on the way back to user mode */
void arch_do_signal_or_restart(struct pt_regs *regs)
{
	unsigned long continue_addr = 0, restart_addr = 0;
	int retval = 0;
	struct ksignal ksig;
	bool syscall = regs->syscallno != NO_SYSCALL;

	if (syscall) {
		continue_addr = regs->ea;
		restart_addr = continue_addr - 4;	/* the scall */
		retval = regs->r1;

		/* a second signal must not restart it once more */
		regs->syscallno = NO_SYSCALL;

		/*
		 * Prepare for the restart here, so that a debugger sees the
		 * already changed pc.
		 */
		switch (retval) {
		case -ERESTARTNOHAND:
		case -ERESTARTSYS:
		case -ERESTARTNOINTR:
		case -ERESTART_RESTARTBLOCK:
			regs->r1 = regs->orig_r1;
			regs->ea = restart_addr;
			break;
		}
	}

	if (get_signal(&ksig)) {
		/* depending on the signal the call fails with EINTR instead */
		if (syscall && regs->ea == restart_addr &&
		    (retval == -ERESTARTNOHAND ||
		     retval == -ERESTART_RESTARTBLOCK ||
		     (retval == -ERESTARTSYS &&
		      !(ksig.ka.sa.sa_flags & SA_RESTART)))) {
			regs->r1 = -EINTR;
			regs->ea = continue_addr;
		}
		handle_signal(&ksig, regs);
		return;
	}

	if (syscall && regs->ea == restart_addr &&
	    retval == -ERESTART_RESTARTBLOCK)
		regs->r8 = __NR_restart_syscall;

	restore_saved_sigmask();
}
