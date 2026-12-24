/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_LM32_FLAT_H
#define _ASM_LM32_FLAT_H

#include <linux/sched.h>
#include <linux/unaligned.h>

/*
 * The top three bits of a relocation entry give its type.  An instruction
 * holds only one half of a 32-bit address, so elf2flt puts a PERSIST entry
 * with the upper half of the unrelocated address before the HI16 and LO16
 * entries that need it.
 */
#define FLAT_LM32_RELOC_TYPE(relval)	((relval) >> 29)
#define FLAT_LM32_RELOC_TYPE_32_BIT	0
#define FLAT_LM32_RELOC_TYPE_HI16_BIT	1
#define FLAT_LM32_RELOC_TYPE_LO16_BIT	2
#define FLAT_LM32_RELOC_TYPE_PERSIST	3

/* a PERSIST entry has no address of its own, 0 is always a valid one */
#define flat_get_relocate_addr flat_get_relocate_addr
static inline u32 flat_get_relocate_addr(u32 relval)
{
	if (FLAT_LM32_RELOC_TYPE(relval) == FLAT_LM32_RELOC_TYPE_PERSIST)
		return 0;
	return relval & 0x1fffffff;
}

static inline int flat_get_addr_from_rp(u32 __user *rp, u32 relval, u32 flags,
					u32 *addr)
{
	switch (FLAT_LM32_RELOC_TYPE(relval)) {
	case FLAT_LM32_RELOC_TYPE_32_BIT:
		*addr = get_unaligned((__force u32 *)rp);
		return 0;
	case FLAT_LM32_RELOC_TYPE_HI16_BIT:
	case FLAT_LM32_RELOC_TYPE_LO16_BIT:
		/* the immediate is the low half of the instruction */
		*addr = (current->thread.flat_persistent << 16) |
			((__force u16 *)rp)[1];
		return 0;
	case FLAT_LM32_RELOC_TYPE_PERSIST:
		current->thread.flat_persistent = relval & 0xffff;
		*addr = 0;	/* nothing to relocate */
		return 0;
	}
	return -ENOEXEC;
}

static inline int flat_put_addr_at_rp(u32 __user *rp, u32 addr, u32 relval)
{
	switch (FLAT_LM32_RELOC_TYPE(relval)) {
	case FLAT_LM32_RELOC_TYPE_32_BIT:
		put_unaligned(addr, (__force u32 *)rp);
		return 0;
	case FLAT_LM32_RELOC_TYPE_HI16_BIT:
		((__force u16 *)rp)[1] = addr >> 16;
		return 0;
	case FLAT_LM32_RELOC_TYPE_LO16_BIT:
		((__force u16 *)rp)[1] = addr;
		return 0;
	}
	return -ENOEXEC;
}

#endif /* _ASM_LM32_FLAT_H */
