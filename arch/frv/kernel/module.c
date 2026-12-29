// SPDX-License-Identifier: GPL-2.0-or-later
/* module.c: FRV specific module loading bits
 *
 * Copyright (C) 2006 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 * - Derived from arch/i386/kernel/module.c, Copyright (C) 2001 Rusty Russell.
 */
#include <linux/moduleloader.h>
#include <linux/elf.h>
#include <linux/kernel.h>
#include <linux/unaligned.h>

/*
 * Modules are built with -G0 -mlong-calls, so there are neither references to
 * the small data area nor direct calls to the kernel.
 */
int apply_relocate_add(Elf32_Shdr *sechdrs, const char *strtab,
		       unsigned int symindex, unsigned int relsec,
		       struct module *me)
{
	Elf32_Shdr *relhdr = &sechdrs[relsec];
	Elf32_Rela *rel = (void *)relhdr->sh_addr;
	void *base = (void *)sechdrs[relhdr->sh_info].sh_addr;
	unsigned int i;

	for (i = 0; i < relhdr->sh_size / sizeof(*rel); i++, rel++) {
		/* undefined symbols have been resolved already */
		Elf32_Sym *sym = (Elf32_Sym *)sechdrs[symindex].sh_addr +
				 ELF32_R_SYM(rel->r_info);
		u32 *loc = base + rel->r_offset;
		u32 val = sym->st_value + rel->r_addend;
		s32 disp = val - (u32)loc;

		switch (ELF32_R_TYPE(rel->r_info)) {
		case R_FRV_NONE:
			break;
		case R_FRV_32:
			put_unaligned(val, loc);
			break;
		case R_FRV_LO16:
			*loc = (*loc & 0xffff0000) | (val & 0xffff);
			break;
		case R_FRV_HI16:
			*loc = (*loc & 0xffff0000) | (val >> 16);
			break;
		case R_FRV_LABEL16:
			if (disp & 3 || disp != sign_extend32(disp, 17))
				goto overflow;
			*loc = (*loc & 0xffff0000) | ((disp >> 2) & 0xffff);
			break;
		case R_FRV_LABEL24:
			if (disp & 3 || disp != sign_extend32(disp, 25))
				goto overflow;
			disp >>= 2;
			*loc = (*loc & 0x81fc0000) | (disp & 0x3ffff) |
			       ((disp & 0xfc0000) << 7);
			break;
		default:
			pr_err("module %s: unknown relocation: %u\n",
			       me->name, ELF32_R_TYPE(rel->r_info));
			return -ENOEXEC;
		}
	}

	return 0;

overflow:
	pr_err("module %s: relocation %u out of range\n", me->name,
	       ELF32_R_TYPE(rel->r_info));
	return -ENOEXEC;
}
