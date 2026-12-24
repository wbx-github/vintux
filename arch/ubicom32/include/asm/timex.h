/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_TIMEX_H
#define _ASM_UBICOM32_TIMEX_H

#include <asm/ubicom32.h>

#define CLOCK_TICK_RATE		266000000

/* the low 32 bits of the free running core clock counter */
typedef unsigned long cycles_t;

static inline cycles_t get_cycles(void)
{
	return UBICOM32_IO_TIMER->sysval;
}
#define get_cycles get_cycles

extern void timer_set(int timervector, unsigned int cycles);
extern int timer_alloc(void);
extern void timer_free(int interrupt);

#include <asm-generic/timex.h>

#endif /* _ASM_UBICOM32_TIMEX_H */
