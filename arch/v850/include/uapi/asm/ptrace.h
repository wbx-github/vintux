/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
/*
 * Access to CPU registers
 *
 *  Copyright (C) 2002,03  NEC Electronics Corporation
 *  Copyright (C) 2002,03  Miles Bader <miles@gnu.org>
 */
#ifndef _UAPI_ASM_V850_PTRACE_H
#define _UAPI_ASM_V850_PTRACE_H

/* general purpose registers with special meanings */
#define GPR_ZERO	0	/* constant zero */
#define GPR_ASM		1	/* reserved for assembler */
#define GPR_SP		3	/* stack pointer */
#define GPR_GP		4	/* global data pointer */
#define GPR_TP		5	/* text pointer */
#define GPR_EP		30	/* element pointer */
#define GPR_LP		31	/* link pointer (current return address) */

/* These aren't official names, but they make some code more descriptive. */
#define GPR_ARG0	6
#define GPR_ARG1	7
#define GPR_ARG2	8
#define GPR_ARG3	9
#define GPR_RVAL0	10
#define GPR_RVAL1	11
#define GPR_RVAL	GPR_RVAL0

#define NUM_GPRS	32

#ifndef __ASSEMBLY__

typedef unsigned long v850_reg_t;

/* How processor state is stored on the stack during a syscall/signal. */
struct pt_regs {
	/*
	 * General purpose registers. r0 is always 0, its place is used for
	 * the number of the system call, or -1 outside of a system call.
	 */
	v850_reg_t gpr[NUM_GPRS];

	v850_reg_t pc;		/* program counter */
	v850_reg_t psw;		/* program status word */

	/* Registers used by the callt instruction: */
	v850_reg_t ctpc;	/* saved program counter */
	v850_reg_t ctpsw;	/* saved psw */
	v850_reg_t ctbp;	/* base pointer for callt table */

	char kernel_mode;	/* 1 if in kernel mode, 0 if user mode */
};

#endif /* !__ASSEMBLY__ */

/* The number of bytes used to store each register. */
#define _PT_REG_SIZE	4

/* Offset of a general purpose register in a struct pt_regs. */
#define PT_GPR(num)	((num) * _PT_REG_SIZE)

/* Offsets of various special registers & fields in a struct pt_regs. */
#define PT_PC		((NUM_GPRS + 0) * _PT_REG_SIZE)
#define PT_PSW		((NUM_GPRS + 1) * _PT_REG_SIZE)
#define PT_CTPC		((NUM_GPRS + 2) * _PT_REG_SIZE)
#define PT_CTPSW	((NUM_GPRS + 3) * _PT_REG_SIZE)
#define PT_CTBP		((NUM_GPRS + 4) * _PT_REG_SIZE)
#define PT_KERNEL_MODE	((NUM_GPRS + 5) * _PT_REG_SIZE)

/* Size of struct pt_regs, including alignment. */
#define PT_SIZE		((NUM_GPRS + 6) * _PT_REG_SIZE)

/*
 * These are magic values for PTRACE_PEEKUSR that return info about where
 * a process is located in memory.
 */
#define PT_TEXT_ADDR	(PT_SIZE + 1)
#define PT_TEXT_LEN	(PT_SIZE + 2)
#define PT_DATA_ADDR	(PT_SIZE + 3)

#endif /* _UAPI_ASM_V850_PTRACE_H */
