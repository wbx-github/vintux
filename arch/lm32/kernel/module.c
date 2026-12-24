// SPDX-License-Identifier: GPL-2.0
#include <linux/elf.h>
#include <linux/kernel.h>
#include <linux/moduleloader.h>
#include <linux/sizes.h>
#include <linux/string.h>

/*
 * calli and bi reach +-128 MiB, but QEMU (up to 6.0, the last version with
 * lm32) sign extends the offset wrongly and only gets +-32 MiB right.  Modules
 * can be anywhere in the memory without an MMU, so go through a veneer for
 * everything farther than that:
 *
 *	mvhi	r10, hi(target)
 *	ori	r10, r10, lo(target)
 *	b	r10
 *
 * r10 is call clobbered and not used for arguments.
 */
#define CALL_RANGE	SZ_32M

struct plt_entry {
	u32 insn[3];
};

static u32 module_plt_entry(Elf32_Shdr *sechdrs, struct module *me, u32 target)
{
	struct plt_entry *plt;
	unsigned int i;

	plt = (void *)sechdrs[me->arch.plt_shndx].sh_addr;

	for (i = 0; i < me->arch.plt_max; i++, plt++) {
		const struct plt_entry new = { {
			0x780a0000 | (target >> 16),
			0x394a0000 | (target & 0xffff),
			0xc1400000,
		} };

		if (!plt->insn[0])
			*plt = new;
		if (!memcmp(plt, &new, sizeof(new)))
			return (u32)plt;
	}
	return 0;
}

int module_frob_arch_sections(Elf_Ehdr *hdr, Elf_Shdr *sechdrs,
			      char *secstrings, struct module *me)
{
	unsigned int i, j, count = 0;
	Elf32_Shdr *plt = NULL;
	Elf32_Sym *syms = NULL;

	for (i = 1; i < hdr->e_shnum; i++) {
		if (!strcmp(secstrings + sechdrs[i].sh_name, ".plt")) {
			plt = &sechdrs[i];
			me->arch.plt_shndx = i;
		} else if (sechdrs[i].sh_type == SHT_SYMTAB) {
			syms = (void *)hdr + sechdrs[i].sh_offset;
		}
	}
	if (!plt || !syms) {
		pr_err("%s: no .plt section or symbol table\n", me->name);
		return -ENOEXEC;
	}

	/* the worst case: every call to another section needs a veneer */
	for (i = 1; i < hdr->e_shnum; i++) {
		Elf32_Rela *rel = (void *)hdr + sechdrs[i].sh_offset;

		if (sechdrs[i].sh_type != SHT_RELA)
			continue;
		if (!(sechdrs[sechdrs[i].sh_info].sh_flags & SHF_EXECINSTR))
			continue;
		for (j = 0; j < sechdrs[i].sh_size / sizeof(*rel); j++)
			if (ELF32_R_TYPE(rel[j].r_info) == R_LM32_CALL &&
			    syms[ELF32_R_SYM(rel[j].r_info)].st_shndx !=
			    sechdrs[i].sh_info)
				count++;
	}

	me->arch.plt_max = count;
	plt->sh_type = SHT_NOBITS;
	plt->sh_flags = SHF_EXECINSTR | SHF_ALLOC;
	plt->sh_addralign = sizeof(u32);
	plt->sh_size = count * sizeof(struct plt_entry);
	return 0;
}

int apply_relocate_add(Elf32_Shdr *sechdrs, const char *strtab,
		       unsigned int symindex, unsigned int relsec,
		       struct module *me)
{
	Elf32_Rela *rel = (void *)sechdrs[relsec].sh_addr;
	unsigned int i;

	for (i = 0; i < sechdrs[relsec].sh_size / sizeof(*rel); i++) {
		u32 *loc = (void *)sechdrs[sechdrs[relsec].sh_info].sh_addr +
			   rel[i].r_offset;
		Elf32_Sym *sym = (Elf32_Sym *)sechdrs[symindex].sh_addr +
				 ELF32_R_SYM(rel[i].r_info);
		u32 val = sym->st_value + rel[i].r_addend;
		s32 offset = val - (u32)loc;

		switch (ELF32_R_TYPE(rel[i].r_info)) {
		case R_LM32_NONE:
			break;
		case R_LM32_8:
			*(u8 *)loc = val;
			break;
		case R_LM32_16:
			*(u16 *)loc = val;
			break;
		case R_LM32_32:
			/* may be unaligned in a packed structure */
			memcpy(loc, &val, sizeof(val));
			break;
		case R_LM32_HI16:
			*loc = (*loc & 0xffff0000) | (val >> 16);
			break;
		case R_LM32_LO16:
			*loc = (*loc & 0xffff0000) | (val & 0xffff);
			break;
		case R_LM32_CALL:
			if (offset < -CALL_RANGE || offset >= CALL_RANGE) {
				val = module_plt_entry(sechdrs, me, val);
				if (!val)
					goto overflow;
				offset = val - (u32)loc;
				if (offset < -CALL_RANGE ||
				    offset >= CALL_RANGE)
					goto overflow;
			}
			*loc = (*loc & 0xfc000000) |
			       ((offset >> 2) & 0x03ffffff);
			break;
		case R_LM32_BRANCH:
			if (offset < -SZ_128K || offset >= SZ_128K)
				goto overflow;
			*loc = (*loc & 0xffff0000) | ((offset >> 2) & 0xffff);
			break;
		default:
			pr_err("%s: unknown relocation: %u\n", me->name,
			       ELF32_R_TYPE(rel[i].r_info));
			return -ENOEXEC;
		}
		continue;
overflow:
		pr_err("%s: relocation out of range: %s\n", me->name,
		       strtab + sym->st_name);
		return -ENOEXEC;
	}
	return 0;
}
