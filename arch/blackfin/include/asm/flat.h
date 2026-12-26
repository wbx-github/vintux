/*
 * uClinux flat-format executables
 *
 * Copyright 2003-2009 Analog Devices Inc.
 *
 * Licensed under the GPL-2
 */

#ifndef __BLACKFIN_FLAT_H__
#define __BLACKFIN_FLAT_H__

#include <linux/unaligned.h>

extern int bfin_get_addr_from_rp(u32 *ptr, u32 relval, u32 flags, u32 *addr,
				 u32 persistent);

extern void bfin_put_addr_at_rp(u32 *ptr, u32 addr, u32 relval);

static inline int flat_get_addr_from_rp_persistent(u32 __user *rp, u32 relval,
		u32 flags, u32 *addr, u32 persistent)
{
	return bfin_get_addr_from_rp((__force u32 *)rp, relval, flags, addr,
				     persistent);
}

static inline int flat_put_addr_at_rp(u32 __user *rp, u32 val, u32 relval)
{
	bfin_put_addr_at_rp((__force u32 *)rp, val, relval);
	return 0;
}

/* Convert a relocation entry into an address.  */
static inline unsigned long
flat_get_relocate_addr (unsigned long relval)
{
	return relval & 0x03ffffff; /* Mask out top 6 bits */
}
#define flat_get_relocate_addr flat_get_relocate_addr

static inline bool flat_set_persistent(u32 relval, u32 *persistent)
{
	int type = (relval >> 26) & 7;
	if (type == 3) {
		*persistent = relval << 16;
		return true;
	}
	return false;
}
#define flat_set_persistent flat_set_persistent

#endif				/* __BLACKFIN_FLAT_H__ */
