/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_LM32_ELF_H
#define _ASM_LM32_ELF_H

#include <linux/elf-em.h>
#include <asm/ptrace.h>

/* relocations, see binutils include/elf/lm32.h */
#define R_LM32_NONE		0
#define R_LM32_8		1
#define R_LM32_16		2
#define R_LM32_32		3
#define R_LM32_HI16		4
#define R_LM32_LO16		5
#define R_LM32_GPREL16		6
#define R_LM32_CALL		7
#define R_LM32_BRANCH		8

#define EM_LM32			138	/* LatticeMico32 */

typedef unsigned long elf_greg_t;
#define ELF_NGREG	(sizeof(struct user_pt_regs) / sizeof(elf_greg_t))
typedef elf_greg_t elf_gregset_t[ELF_NGREG];

/* LM32 does not have fp regs */
typedef unsigned long elf_fpregset_t;

#define elf_check_arch(x)	((x)->e_machine == EM_LM32)

#define ELF_CLASS		ELFCLASS32
#define ELF_DATA		ELFDATA2MSB
#define ELF_ARCH		EM_LM32

#define ELF_CORE_COPY_REGS(dest, regs) \
	(*(struct user_pt_regs *)&(dest) = (regs)->user_regs);

#define ELF_EXEC_PAGESIZE	4096
#define ELF_ET_DYN_BASE		0xD0000000UL
#define ELF_HWCAP		(0)
#define ELF_PLATFORM		(NULL)
#define ELF_PLAT_INIT(_r, load_addr)	do { } while (0)

#endif /* _ASM_LM32_ELF_H */
