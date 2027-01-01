/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __ASM_METAG_TIMEX_H
#define __ASM_METAG_TIMEX_H

#include <asm-generic/timex.h>
#include <linux/bitops.h>
#include <asm/core_reg.h>
#include <asm/metag_regs.h>

/*
 * The clocksource only runs at 1MHz, so the RNG sees the same value several
 * times in a row and needs a multiple of the time to get ready.  Mix in the
 * number of instructions issued for this thread (24 bits).
 */
static inline unsigned long random_get_entropy(void)
{
	return __core_reg_get(TXTACTCYC) ^
	       rol32(random_get_entropy_fallback(), 16);
}
#define random_get_entropy random_get_entropy

#endif /* __ASM_METAG_TIMEX_H */
