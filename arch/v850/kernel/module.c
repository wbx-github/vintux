// SPDX-License-Identifier: GPL-2.0
/*
 * Architecture-specific module functions
 *
 *  Copyright (C) 2002,03  NEC Electronics Corporation
 *  Copyright (C) 2002,03  Miles Bader <miles@gnu.org>
 */

#include <linux/elf.h>
#include <linux/module.h>
#include <linux/moduleloader.h>
#include <linux/unaligned.h>

int apply_relocate_add(Elf32_Shdr *sechdrs, const char *strtab,
		       unsigned int symindex, unsigned int relsec,
		       struct module *mod)
{
	Elf32_Rela *rela = (void *)sechdrs[relsec].sh_addr;
	unsigned int i;

	for (i = 0; i < sechdrs[relsec].sh_size / sizeof(*rela); i++) {
		/* This is where to make the change, half-word aligned */
		void *loc = (void *)sechdrs[sechdrs[relsec].sh_info].sh_addr +
			    rela[i].r_offset;
		u16 *insn = loc;
		/*
		 * This is the symbol it is referring to. Note that all
		 * undefined symbols have been resolved.
		 */
		Elf32_Sym *sym = (Elf32_Sym *)sechdrs[symindex].sh_addr +
				 ELF32_R_SYM(rela[i].r_info);
		u32 val = sym->st_value + rela[i].r_addend;

		switch (ELF32_R_TYPE(rela[i].r_info)) {
		case R_V810_NONE:
			break;
		case R_V810_HWORD:
			*insn = val;
			break;
		case R_V810_WORD:
			put_unaligned(val, (u32 *)loc);
			break;
		case R_V850_PCR22:
			val -= (u32)loc;
			/* calls are compiled with -mlong-calls */
			if ((s32)val > 0x1fffff || (s32)val < -0x200000) {
				pr_err("module %s: %s is out of range\n",
				       mod->name, strtab + sym->st_name);
				return -ENOEXEC;
			}
			insn[0] = (insn[0] & 0xffc0) |	/* opcode + reg */
				  ((val >> 16) & 0x3f);	/* offs high */
			insn[1] = val & 0xffff;		/* offs low */
			break;
		default:
			pr_err("module %s: Unknown reloc: %u\n",
			       mod->name, ELF32_R_TYPE(rela[i].r_info));
			return -ENOEXEC;
		}
	}

	return 0;
}
