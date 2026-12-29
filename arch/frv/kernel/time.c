// SPDX-License-Identifier: GPL-2.0-or-later
/* time.c: FRV arch-specific time handling
 *
 * Copyright (C) 2003-5 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 * - Derived from arch/m68k/kernel/time.c
 */

#include <linux/errno.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/kernel.h>
#include <linux/timekeeping.h>

#include <asm/io.h>
#include <asm/irq.h>
#include <asm/timer-regs.h>
#include <asm/mb-regs.h>

#include "local.h"

unsigned long __nongprelbss __clkin_clock_speed_HZ;
unsigned long __nongprelbss __ext_bus_clock_speed_HZ;
unsigned long __nongprelbss __res_bus_clock_speed_HZ;
unsigned long __nongprelbss __sdram_clock_speed_HZ;
unsigned long __nongprelbss __core_bus_clock_speed_HZ;
unsigned long __nongprelbss __core_clock_speed_HZ;
unsigned long __nongprelbss __dsu_clock_speed_HZ;
unsigned long __nongprelbss __serial_clock_speed_HZ;
unsigned long __delay_loops_MHz;

/*
 * timer_interrupt() needs to keep up the real-time clock,
 * as well as do the process accounting
 */
static irqreturn_t timer_interrupt(int irq, void *dummy)
{
	legacy_timer_tick(1);

	return IRQ_HANDLED;
}

void time_divisor_init(void)
{
	unsigned short base, pre, prediv;

	/* set the scheduling timer going */
	pre = 1;
	prediv = 4;
	base = __res_bus_clock_speed_HZ / pre / HZ / (1 << prediv);

	__set_TPRV(pre);
	__set_TxCKSL_DATA(0, prediv);
	__set_TCTR(TCTR_SC_CTR0 | TCTR_RL_RW_LH8 | TCTR_MODE_2);
	__set_TCSR_DATA(0, base & 0xff);
	__set_TCSR_DATA(0, base >> 8);
}

void __init time_init(void)
{
	/* install scheduling interrupt handler */
	if (request_irq(IRQ_CPU_TIMER0, timer_interrupt, IRQF_TIMER, "timer",
			NULL))
		panic("Unable to get the timer interrupt\n");

	time_divisor_init();
}
