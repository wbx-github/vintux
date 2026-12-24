// SPDX-License-Identifier: GPL-2.0
/*
 * This program is used to generate definitions needed by assembly language
 * modules and by the inline assembly of the PIC thread.
 */
#define COMPILE_OFFSETS

#include <linux/stddef.h>
#include <linux/sched.h>
#include <linux/kernel_stat.h>
#include <linux/ptrace.h>
#include <linux/kbuild.h>
#include <asm/thread_info.h>

int main(void)
{
	OFFSET(TI_TASK, thread_info, task);
	OFFSET(TI_FLAGS, thread_info, flags);

	DEFINE(PT_D0, offsetof(struct pt_regs, dn[0]));
	DEFINE(PT_D1, offsetof(struct pt_regs, dn[1]));
	DEFINE(PT_D2, offsetof(struct pt_regs, dn[2]));
	DEFINE(PT_D3, offsetof(struct pt_regs, dn[3]));
	DEFINE(PT_D4, offsetof(struct pt_regs, dn[4]));
	DEFINE(PT_D5, offsetof(struct pt_regs, dn[5]));
	DEFINE(PT_D6, offsetof(struct pt_regs, dn[6]));
	DEFINE(PT_D7, offsetof(struct pt_regs, dn[7]));
	DEFINE(PT_D8, offsetof(struct pt_regs, dn[8]));
	DEFINE(PT_D9, offsetof(struct pt_regs, dn[9]));
	DEFINE(PT_D10, offsetof(struct pt_regs, dn[10]));
	DEFINE(PT_D11, offsetof(struct pt_regs, dn[11]));
	DEFINE(PT_D12, offsetof(struct pt_regs, dn[12]));
	DEFINE(PT_D13, offsetof(struct pt_regs, dn[13]));
	DEFINE(PT_D14, offsetof(struct pt_regs, dn[14]));
	DEFINE(PT_D15, offsetof(struct pt_regs, dn[15]));
	DEFINE(PT_A0, offsetof(struct pt_regs, an[0]));
	DEFINE(PT_A1, offsetof(struct pt_regs, an[1]));
	DEFINE(PT_A2, offsetof(struct pt_regs, an[2]));
	DEFINE(PT_A3, offsetof(struct pt_regs, an[3]));
	DEFINE(PT_A4, offsetof(struct pt_regs, an[4]));
	DEFINE(PT_A5, offsetof(struct pt_regs, an[5]));
	DEFINE(PT_A6, offsetof(struct pt_regs, an[6]));
	DEFINE(PT_A7, offsetof(struct pt_regs, an[7]));
	DEFINE(PT_SP, offsetof(struct pt_regs, an[7]));
	DEFINE(PT_ACC0HI, offsetof(struct pt_regs, acc0[0]));
	DEFINE(PT_ACC0LO, offsetof(struct pt_regs, acc0[1]));
	DEFINE(PT_MAC_RC16, offsetof(struct pt_regs, mac_rc16));
	DEFINE(PT_ACC1HI, offsetof(struct pt_regs, acc1[0]));
	DEFINE(PT_ACC1LO, offsetof(struct pt_regs, acc1[1]));
	DEFINE(PT_SOURCE3, offsetof(struct pt_regs, source3));
	DEFINE(PT_INST_CNT, offsetof(struct pt_regs, inst_cnt));
	DEFINE(PT_CSR, offsetof(struct pt_regs, csr));
	DEFINE(PT_DUMMY_UNUSED, offsetof(struct pt_regs, dummy_unused));
	DEFINE(PT_INT_MASK0, offsetof(struct pt_regs, int_mask0));
	DEFINE(PT_INT_MASK1, offsetof(struct pt_regs, int_mask1));
	DEFINE(PT_TRAP_CAUSE, offsetof(struct pt_regs, trap_cause));
	DEFINE(PT_PC, offsetof(struct pt_regs, pc));
	DEFINE(PT_ORIGINAL_D0, offsetof(struct pt_regs, original_dn_0));
	DEFINE(PT_FRAME_TYPE, offsetof(struct pt_regs, frame_type));
	DEFINE(PT_PREVIOUS_PC, offsetof(struct pt_regs, previous_pc));
	DEFINE(PT_NESTING_LEVEL, offsetof(struct pt_regs, nesting_level));
	DEFINE(PT_THREAD_TYPE, offsetof(struct pt_regs, thread_type));
	DEFINE(PT_INT_MASK2, offsetof(struct pt_regs, int_mask2));
	DEFINE(PT_UCSR, offsetof(struct pt_regs, ucsr));
	DEFINE(PT_SIZE, sizeof(struct pt_regs));

	DEFINE(ASM_THREAD_SIZE, THREAD_SIZE);
	return 0;
}
