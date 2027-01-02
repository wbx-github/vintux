/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_ELF_H
#define _ASM_V850_ELF_H

#include <linux/elf-em.h>
#include <asm/ptrace.h>

typedef unsigned long elf_greg_t;
#define ELF_NGREG	(sizeof(struct pt_regs) / sizeof(elf_greg_t))
typedef elf_greg_t elf_gregset_t[ELF_NGREG];
typedef unsigned long elf_fpregset_t;

/* The binutils use EM_V800 for objects with the RH850 ABI. */
#define elf_check_arch(x) \
	((x)->e_machine == EM_V850 || (x)->e_machine == EM_V800)

#define ELF_CLASS	ELFCLASS32
#define ELF_DATA	ELFDATA2LSB
#define ELF_ARCH	EM_V850

#define ELF_PLAT_INIT(_r, load_addr)	do { } while (0)
#define ELF_EXEC_PAGESIZE	4096
#define ELF_ET_DYN_BASE		0
#define ELF_HWCAP		(0)
#define ELF_PLATFORM		(NULL)

/* relocation types that are used in modules */
#define R_V810_NONE		0x30
#define R_V810_HWORD		0x32
#define R_V810_WORD		0x33
#define R_V850_PCR22		0x46

#endif /* _ASM_V850_ELF_H */
