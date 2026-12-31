/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2004-2006 Atmel Corporation
 */
#ifndef __ASM_AVR32_TIMEX_H
#define __ASM_AVR32_TIMEX_H

#include <asm/sysreg.h>

typedef unsigned long cycles_t;

static inline cycles_t get_cycles(void)
{
	return sysreg_read(COUNT);
}
#define get_cycles get_cycles

#endif /* __ASM_AVR32_TIMEX_H */
