// SPDX-License-Identifier: GPL-2.0
/*
 * Signal handling
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 *  Copyright (C) 1999,2000,2002  Niibe Yutaka & Kaz Kojima
 *  Copyright (C) 1991,1992  Linus Torvalds
 */

#include <linux/kernel.h>
#include <linux/ptrace.h>
#include <linux/resume_user_mode.h>
#include <linux/sched.h>
#include <linux/sched/task_stack.h>
#include <linux/signal.h>
#include <linux/syscalls.h>
#include <linux/uaccess.h>
#include <linux/unistd.h>

#include <asm/syscalls.h>
#include <asm/traps.h>
#include <asm/ucontext.h>

struct sigframe {
	struct sigcontext sc;
	unsigned long extramask[_NSIG_WORDS - 1];
	unsigned long tramp[2];		/* signal trampoline */
};

struct rt_sigframe {
	struct siginfo info;
	struct ucontext uc;
	unsigned long tramp[2];		/* signal trampoline */
};

static int restore_sigcontext(struct pt_regs *regs,
			      struct sigcontext __user *sc)
{
	struct pt_regs new;

	/* Always make any pending restarted system calls return -EINTR */
	current->restart_block.fn = do_no_restart_syscall;

	if (__copy_from_user(&new, &sc->regs, sizeof(new)))
		return -EFAULT;

	/* user space can't decide about these */
	new.psw &= PSW_FLAGS;
	new.ctpsw &= PSW_FLAGS;
	new.kernel_mode = 0;
	*regs = new;
	/* do not restart sigreturn */
	PT_REGS_SET_SYSCALL(regs, -1);

	return 0;
}

asmlinkage long sys_sigreturn(void)
{
	struct pt_regs *regs = current_pt_regs();
	struct sigframe __user *frame;
	sigset_t set;

	frame = (struct sigframe __user *)regs->gpr[GPR_SP];
	if (!access_ok(frame, sizeof(*frame)))
		goto badframe;

	if (__get_user(set.sig[0], &frame->sc.oldmask) ||
	    __copy_from_user(&set.sig[1], &frame->extramask,
			     sizeof(frame->extramask)))
		goto badframe;
	set_current_blocked(&set);

	if (restore_sigcontext(regs, &frame->sc))
		goto badframe;

	/* entry.S stores it again */
	return regs->gpr[GPR_RVAL];

badframe:
	force_sig(SIGSEGV);
	return 0;
}

asmlinkage long sys_rt_sigreturn(void)
{
	struct pt_regs *regs = current_pt_regs();
	struct rt_sigframe __user *frame;
	sigset_t set;

	frame = (struct rt_sigframe __user *)regs->gpr[GPR_SP];
	if (!access_ok(frame, sizeof(*frame)))
		goto badframe;

	if (__copy_from_user(&set, &frame->uc.uc_sigmask, sizeof(set)))
		goto badframe;
	set_current_blocked(&set);

	if (restore_sigcontext(regs, &frame->uc.uc_mcontext))
		goto badframe;

	if (restore_altstack(&frame->uc.uc_stack))
		goto badframe;

	return regs->gpr[GPR_RVAL];

badframe:
	force_sig(SIGSEGV);
	return 0;
}

static int setup_sigcontext(struct sigcontext __user *sc, struct pt_regs *regs,
			    unsigned long mask)
{
	return __copy_to_user(&sc->regs, regs, sizeof(*regs)) ||
	       __put_user(mask, &sc->oldmask);
}

static void __user *get_sigframe(struct ksignal *ksig, struct pt_regs *regs,
				 size_t size)
{
	unsigned long sp = sigsp(regs->gpr[GPR_SP], ksig);

	return (void __user *)((sp - size) & -8UL);
}

/*
 * Set up to return from userspace. If provided, use a stub already in
 * userspace.
 */
static int setup_return(struct ksignal *ksig, struct pt_regs *regs,
			unsigned long __user *tramp, unsigned int nr)
{
	int err = 0;

	if (ksig->ka.sa.sa_flags & SA_RESTORER) {
		regs->gpr[GPR_LP] = (unsigned long)ksig->ka.sa.sa_restorer;
	} else {
		/* addi nr, r0, r12 */
		err |= __put_user(0x6600 | (nr << 16), tramp);
		/* trap 0 */
		err |= __put_user(0x010007e0, tramp + 1);

		regs->gpr[GPR_LP] = (unsigned long)tramp;
		flush_icache_user_range((unsigned long)tramp,
					(unsigned long)(tramp + 2));
	}

	return err;
}

static int setup_frame(struct ksignal *ksig, sigset_t *set,
		       struct pt_regs *regs)
{
	struct sigframe __user *frame = get_sigframe(ksig, regs,
						     sizeof(*frame));

	if (!access_ok(frame, sizeof(*frame)))
		return -EFAULT;

	if (setup_sigcontext(&frame->sc, regs, set->sig[0]) ||
	    __copy_to_user(frame->extramask, &set->sig[1],
			   sizeof(frame->extramask)) ||
	    setup_return(ksig, regs, frame->tramp, __NR_sigreturn))
		return -EFAULT;

	regs->gpr[GPR_SP] = (unsigned long)frame;
	regs->gpr[GPR_ARG1] = (unsigned long)&frame->sc;
	return 0;
}

static int setup_rt_frame(struct ksignal *ksig, sigset_t *set,
			  struct pt_regs *regs)
{
	struct rt_sigframe __user *frame = get_sigframe(ksig, regs,
							sizeof(*frame));

	if (!access_ok(frame, sizeof(*frame)))
		return -EFAULT;

	if (copy_siginfo_to_user(&frame->info, &ksig->info) ||
	    __put_user(0, &frame->uc.uc_flags) ||
	    __put_user(NULL, &frame->uc.uc_link) ||
	    __save_altstack(&frame->uc.uc_stack, regs->gpr[GPR_SP]) ||
	    setup_sigcontext(&frame->uc.uc_mcontext, regs, set->sig[0]) ||
	    __copy_to_user(&frame->uc.uc_sigmask, set, sizeof(*set)) ||
	    setup_return(ksig, regs, frame->tramp, __NR_rt_sigreturn))
		return -EFAULT;

	regs->gpr[GPR_SP] = (unsigned long)frame;
	regs->gpr[GPR_ARG1] = (unsigned long)&frame->info;
	regs->gpr[GPR_ARG2] = (unsigned long)&frame->uc;
	return 0;
}

static void restart_syscall_insn(struct pt_regs *regs, unsigned long nr)
{
	regs->gpr[12] = nr;
	regs->pc -= 4;			/* size of the trap insn */
}

static void handle_signal(struct ksignal *ksig, struct pt_regs *regs)
{
	sigset_t *oldset = sigmask_to_save();
	int ret;

	/* Are we from a system call? */
	if (PT_REGS_SYSCALL(regs) >= 0) {
		switch ((long)regs->gpr[GPR_RVAL]) {
		case -ERESTART_RESTARTBLOCK:
		case -ERESTARTNOHAND:
			regs->gpr[GPR_RVAL] = -EINTR;
			break;
		case -ERESTARTSYS:
			if (!(ksig->ka.sa.sa_flags & SA_RESTART)) {
				regs->gpr[GPR_RVAL] = -EINTR;
				break;
			}
			fallthrough;
		case -ERESTARTNOINTR:
			restart_syscall_insn(regs, PT_REGS_SYSCALL(regs));
			break;
		}
		PT_REGS_SET_SYSCALL(regs, -1);
	}

	if (ksig->ka.sa.sa_flags & SA_SIGINFO)
		ret = setup_rt_frame(ksig, oldset, regs);
	else
		ret = setup_frame(ksig, oldset, regs);

	if (!ret) {
		regs->pc = (unsigned long)ksig->ka.sa.sa_handler;
		regs->gpr[GPR_ARG0] = ksig->sig;
	}

	signal_setup_done(ret, ksig, 0);
}

static void do_signal(struct pt_regs *regs)
{
	struct ksignal ksig;

	if (get_signal(&ksig)) {
		handle_signal(&ksig, regs);
		return;
	}

	/* Restart the system call - no handlers present */
	if (PT_REGS_SYSCALL(regs) >= 0) {
		switch ((long)regs->gpr[GPR_RVAL]) {
		case -ERESTARTNOHAND:
		case -ERESTARTSYS:
		case -ERESTARTNOINTR:
			restart_syscall_insn(regs, PT_REGS_SYSCALL(regs));
			break;
		case -ERESTART_RESTARTBLOCK:
			restart_syscall_insn(regs, __NR_restart_syscall);
			break;
		}
		PT_REGS_SET_SYSCALL(regs, -1);
	}

	restore_saved_sigmask();
}

/* Called before a return to user space, with interrupts disabled. */
asmlinkage void do_work_pending(struct pt_regs *regs)
{
	unsigned long flags;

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
