// SPDX-License-Identifier: GPL-2.0
#define COMPILE_OFFSETS
#include <linux/kbuild.h>
#include <linux/sched.h>
#include <asm/ptrace.h>

int main(void)
{
	OFFSET(TASK_TI_FLAGS, task_struct, thread_info.flags);
	OFFSET(TASK_KSP, task_struct, thread.ksp);
	BLANK();

	/* user space and entry.S know these */
	BUILD_BUG_ON(offsetof(struct pt_regs, pc) != PT_PC);
	BUILD_BUG_ON(offsetof(struct pt_regs, ctbp) != PT_CTBP);
	BUILD_BUG_ON(offsetof(struct pt_regs, kernel_mode) != PT_KERNEL_MODE);
	BUILD_BUG_ON(sizeof(struct pt_regs) != PT_SIZE);

	return 0;
}
