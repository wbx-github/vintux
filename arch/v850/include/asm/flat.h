/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_FLAT_H
#define _ASM_V850_FLAT_H

/*
 * uClinux flat-format executables
 *
 *  Copyright (C) 2002,03  NEC Electronics Corporation
 *  Copyright (C) 2002,03  Miles Bader <miles@gnu.org>
 */

#include <linux/unaligned.h>

/*
 * The relocations of some base pointers can be up to 0x8000 behind the end of
 * the program, to make better use of the signed 16-bit offsets.
 */
#define FLAT_RELOC_SLOP		0x8000

/* We store the type of relocation in the top 4 bits of the relval. */
#define flat_get_relocate_addr(relval)	((relval) & 0x0fffffff)
#define flat_v850_get_reloc_type(relval) ((relval) >> 28)

#define FLAT_V850_R_32		0 /* Normal 32-bit reloc */
#define FLAT_V850_R_HI16S_LO15	1 /* High 16-bits + signed 15-bit low field */
#define FLAT_V850_R_HI16S_LO16	2 /* High 16-bits + signed 16-bit low field */

/*
 * Extract the address to be relocated from the symbol reference at RP;
 * RELVAL is the raw relocation-table entry from which RP is derived.
 * RP is half-word aligned.
 */
static inline int flat_get_addr_from_rp(u32 __user *rp, u32 relval, u32 flags,
					u32 *addr)
{
	s16 *srp = (__force s16 *)rp;

	switch (flat_v850_get_reloc_type(relval)) {
	case FLAT_V850_R_32:
		/* Simple 32-bit address. */
		*addr = get_unaligned((__force u32 *)rp);
		return 0;

	/*
	 * The high and low halves of the address are in the 16 bits at RP, and
	 * the 2nd word of the 32-bit instruction following that. The low half
	 * is _signed_, so add it to the upper half instead of or-ing them.
	 * With LO15 the lowest bit belongs to the instruction.
	 *
	 * Unlike most relocated addresses, these are stored in native
	 * byte-order, but the caller expects network byte-order.
	 */
	case FLAT_V850_R_HI16S_LO16:
		*addr = (__force u32)htonl(((u32)(u16)srp[0] << 16) + srp[2]);
		return 0;
	case FLAT_V850_R_HI16S_LO15:
		*addr = (__force u32)htonl(((u32)(u16)srp[0] << 16) +
					   (srp[2] & ~0x1));
		return 0;
	default:
		return -ENOEXEC;
	}
}

/* Insert the address ADDR into the symbol reference at RP. */
static inline int flat_put_addr_at_rp(u32 __user *rp, u32 addr, u32 relval)
{
	u16 *srp = (__force u16 *)rp;

	switch (flat_v850_get_reloc_type(relval)) {
	case FLAT_V850_R_32:
		put_unaligned(addr, (__force u32 *)rp);
		return 0;

	/* The low half is signed: carry its sign bit to the upper half. */
	case FLAT_V850_R_HI16S_LO16:
		srp[0] = (addr >> 16) + ((addr >> 15) & 0x1);
		srp[2] = addr & 0xFFFF;
		return 0;
	case FLAT_V850_R_HI16S_LO15:
		srp[0] = (addr >> 16) + ((addr >> 15) & 0x1);
		srp[2] = (addr & 0xFFFE) | (srp[2] & 0x1);
		return 0;
	default:
		return -ENOEXEC;
	}
}

#endif /* _ASM_V850_FLAT_H */
