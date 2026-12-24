/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_ELF_H
#define _ASM_UBICOM32_ELF_H

#include <asm/ptrace.h>
#include <linux/elf-em.h>

#define EF_UBICOM32_VMASK	0x0000ffff
#define EF_UBICOM32_PIC		0x80000000	/* -fpic */
#define EF_UBICOM32_FDPIC	0x40000000	/* -mfdpic */

/*
 * Ubicom32 ELF relocation types
 */
#define R_UBICOM32_NONE			0
#define R_UBICOM32_16			1
#define R_UBICOM32_32			2
#define R_UBICOM32_LO16			3
#define R_UBICOM32_HI16			4
#define R_UBICOM32_21_PCREL		5
#define R_UBICOM32_24_PCREL		6
#define R_UBICOM32_HI24			7
#define R_UBICOM32_LO7_S		8
#define R_UBICOM32_LO7_2_S		9
#define R_UBICOM32_LO7_4_S		10
#define R_UBICOM32_LO7_D		11
#define R_UBICOM32_LO7_2_D		12
#define R_UBICOM32_LO7_4_D		13
#define R_UBICOM32_32_HARVARD		14
#define R_UBICOM32_LO7_CALLI		15
#define R_UBICOM32_LO16_CALLI		16
#define R_UBICOM32_GOT_HI24		17
#define R_UBICOM32_GOT_LO7_S		18
#define R_UBICOM32_GOT_LO7_2_S		19
#define R_UBICOM32_GOT_LO7_4_S		20
#define R_UBICOM32_GOT_LO7_D		21
#define R_UBICOM32_GOT_LO7_2_D		22
#define R_UBICOM32_GOT_LO7_4_D		23
#define R_UBICOM32_FUNCDESC_GOT_HI24    24
#define R_UBICOM32_FUNCDESC_GOT_LO7_S   25
#define R_UBICOM32_FUNCDESC_GOT_LO7_2_S 26
#define R_UBICOM32_FUNCDESC_GOT_LO7_4_S 27
#define R_UBICOM32_FUNCDESC_GOT_LO7_D   28
#define R_UBICOM32_FUNCDESC_GOT_LO7_2_D 29
#define R_UBICOM32_FUNCDESC_GOT_LO7_4_D 30
#define R_UBICOM32_GOT_LO7_CALLI        31
#define R_UBICOM32_FUNCDESC_GOT_LO7_CALLI 32
#define R_UBICOM32_FUNCDESC_VALUE       33
#define R_UBICOM32_FUNCDESC             34
#define R_UBICOM32_GOTOFFSET_LO         35
#define R_UBICOM32_GOTOFFSET_HI         36
#define R_UBICOM32_FUNCDESC_GOTOFFSET_LO 37
#define R_UBICOM32_FUNCDESC_GOTOFFSET_HI 38
#define R_UBICOM32_GNU_VTINHERIT        200
#define R_UBICOM32_GNU_VTENTRY          201

typedef unsigned long elf_greg_t;

#define ELF_NGREG (sizeof(struct pt_regs) / sizeof(elf_greg_t))
typedef elf_greg_t elf_gregset_t[ELF_NGREG];

/* The FPU works on the accumulators, there are no extra registers. */
typedef struct {
	unsigned long dummy;
} elf_fpregset_t;

#define elf_check_arch(x) ((x)->e_machine == EM_UBICOM32)
#define elf_check_fdpic(x) ((x)->e_flags & EF_UBICOM32_FDPIC)
#define elf_check_const_displacement(x) ((x)->e_flags & EF_UBICOM32_PIC)

#define ELF_CLASS	ELFCLASS32
#define ELF_DATA	ELFDATA2MSB
#define ELF_ARCH	EM_UBICOM32

#define ELF_PLAT_INIT(_r, load_addr)

#define ELF_FDPIC_PLAT_INIT(_regs, _exec_map_addr, _interp_map_addr,	\
			    _dynamic_addr)				\
do {									\
	(_regs)->dn[1]	= _exec_map_addr;				\
	(_regs)->dn[2]	= _interp_map_addr;				\
	(_regs)->dn[3]	= _dynamic_addr;				\
	(_regs)->an[1]	= 0; /* dl_fini, set by the ldso */		\
} while (0)

#define CORE_DUMP_USE_REGSET
#define ELF_EXEC_PAGESIZE	16384

#define ELF_FDPIC_CORE_EFLAGS	(EF_UBICOM32_FDPIC | (1 << 2))

#define ELF_ET_DYN_BASE		0x90000000UL

#define ELF_HWCAP		0
#define ELF_PLATFORM		NULL

#endif /* _ASM_UBICOM32_ELF_H */
