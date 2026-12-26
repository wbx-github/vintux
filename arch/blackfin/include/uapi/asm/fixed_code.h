/* SPDX-License-Identifier: GPL-2.0+ WITH Linux-syscall-note */
/*
 * This file defines the fixed addresses where userspace programs
 * can find atomic code sequences.
 *
 * Copyright 2007-2008 Analog Devices Inc.
 *
 * Licensed under the GPL-2 or later.
 */

#ifndef _UAPI__BFIN_ASM_FIXED_CODE_H__
#define _UAPI__BFIN_ASM_FIXED_CODE_H__


/* the start of the RAM, it is only different on the BF609 FPGA board */
#ifndef __BFIN_RAM_BASE
#define __BFIN_RAM_BASE		0x0
#endif

#define FIXED_CODE_START	(__BFIN_RAM_BASE + 0x400)

#define SIGRETURN_STUB		(__BFIN_RAM_BASE + 0x400)

#define ATOMIC_SEQS_START	(__BFIN_RAM_BASE + 0x410)

#define ATOMIC_XCHG32		(__BFIN_RAM_BASE + 0x410)
#define ATOMIC_CAS32		(__BFIN_RAM_BASE + 0x420)
#define ATOMIC_ADD32		(__BFIN_RAM_BASE + 0x430)
#define ATOMIC_SUB32		(__BFIN_RAM_BASE + 0x440)
#define ATOMIC_IOR32		(__BFIN_RAM_BASE + 0x450)
#define ATOMIC_AND32		(__BFIN_RAM_BASE + 0x460)
#define ATOMIC_XOR32		(__BFIN_RAM_BASE + 0x470)

#define ATOMIC_SEQS_END		(__BFIN_RAM_BASE + 0x480)

#define SAFE_USER_INSTRUCTION   (__BFIN_RAM_BASE + 0x480)

#define FIXED_CODE_END		(__BFIN_RAM_BASE + 0x490)

#endif /* _UAPI__BFIN_ASM_FIXED_CODE_H__ */
