/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * arch/ubicom32/include/asm/gpio.h
 *   Definitions for GPIO operations on Ubicom32 architecture.
 *
 * (C) Copyright 2009-2010, Ubicom, Inc.
 *
 * This file is part of the Ubicom32 Linux Kernel Port.
 *
 * The Ubicom32 Linux Kernel Port is free software: you can redistribute
 * it and/or modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, either version 2 of the
 * License, or (at your option) any later version.
 *
 * The Ubicom32 Linux Kernel Port is distributed in the hope that it
 * will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See
 * the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with the Ubicom32 Linux Kernel Port.  If not,
 * see <http://www.gnu.org/licenses/>.
 *
 * Ubicom32 implementation derived from (with many thanks):
 *   arch/m68knommu
 *   arch/blackfin
 *   arch/parisc
 */
#ifndef _ASM_UBICOM32_GPIO_H
#define _ASM_UBICOM32_GPIO_H

#include <linux/compiler.h>
#include <asm/irq.h>

/* on-chip GPIOs and expanders */
#define ARCH_NR_GPIOS	         512

/*
 * Macros for manipulating GPIO numbers
 */
#define gpio_bit(gn)			(1 << (gn & 0x1f))
#define gpio_bank(gn)			(gn >> 5)

#define gpio_pin_index(gn)		(gn & 0x1f)
#define gpio_port_index(gn)		(gn >> 5)

#define MAX_UBICOM_ONCHIP_GPIO   (NUM_GPIO_PORT * 32)

#define GPIO_PG0_0	((32 * 0) + 0)
#define GPIO_PG0_1	((32 * 0) + 1)
#define GPIO_PG0_2	((32 * 0) + 2) 
#define GPIO_PG0_3	((32 * 0) + 3)
#define GPIO_PG0_4	((32 * 0) + 4)
#define GPIO_PG0_5	((32 * 0) + 5)
#define GPIO_PG0_6	((32 * 0) + 6)
#define GPIO_PG0_7	((32 * 0) + 7)
#define GPIO_PG0_8	((32 * 0) + 8)
#define GPIO_PG0_9	((32 * 0) + 9)
#define GPIO_PG0_10	((32 * 0) + 10)
#define GPIO_PG0_11	((32 * 0) + 11)
#define GPIO_PG0_12	((32 * 0) + 12)
#define GPIO_PG0_13	((32 * 0) + 13)
#define GPIO_PG0_14	((32 * 0) + 14)
#define GPIO_PG0_15	((32 * 0) + 15)
#define GPIO_PG0_16	((32 * 0) + 16)
#define GPIO_PG0_17	((32 * 0) + 17)
// SKIP PG0_18-19
#define GPIO_PG0_20	((32 * 0) + 20)
#define GPIO_PG0_21	((32 * 0) + 21)

#define GPIO_PG1_0	((32 * 1) + 0)
#define GPIO_PG1_1	((32 * 1) + 1)
#define GPIO_PG1_2	((32 * 1) + 2) 
#define GPIO_PG1_3	((32 * 1) + 3)
#define GPIO_PG1_4	((32 * 1) + 4)
#define GPIO_PG1_5	((32 * 1) + 5)
#define GPIO_PG1_6	((32 * 1) + 6)
#define GPIO_PG1_7	((32 * 1) + 7)
#define GPIO_PG1_8	((32 * 1) + 8)
#define GPIO_PG1_9	((32 * 1) + 9)
#define GPIO_PG1_10	((32 * 1) + 10)
#define GPIO_PG1_11	((32 * 1) + 11)
#define GPIO_PG1_12	((32 * 1) + 12)
#define GPIO_PG1_13	((32 * 1) + 13)
#define GPIO_PG1_14	((32 * 1) + 14)
#define GPIO_PG1_15	((32 * 1) + 15)
#define GPIO_PG1_16	((32 * 1) + 16)
#define GPIO_PG1_17	((32 * 1) + 17)
#define GPIO_PG1_18	((32 * 1) + 18)
#define GPIO_PG1_19	((32 * 1) + 19)
#define GPIO_PG1_20	((32 * 1) + 20)
#define GPIO_PG1_21	((32 * 1) + 21)
#define GPIO_PG1_22	((32 * 1) + 22)
// SKIP PG1_23-26
#define GPIO_PG1_27	((32 * 1) + 27)
#define GPIO_PG1_28	((32 * 1) + 28)
#define GPIO_PG1_29	((32 * 1) + 29)

#define GPIO_PG2_0	((32 * 2) + 0)
#define GPIO_PG2_1	((32 * 2) + 1)
#define GPIO_PG2_2	((32 * 2) + 2) 
#define GPIO_PG2_3	((32 * 2) + 3)
#define GPIO_PG2_4	((32 * 2) + 4)
#define GPIO_PG2_5	((32 * 2) + 5)
#define GPIO_PG2_6	((32 * 2) + 6)
#define GPIO_PG2_7	((32 * 2) + 7)
#define GPIO_PG2_8	((32 * 2) + 8)
#define GPIO_PG2_9	((32 * 2) + 9)
#define GPIO_PG2_10	((32 * 2) + 10)
#define GPIO_PG2_11	((32 * 2) + 11)
#define GPIO_PG2_12	((32 * 2) + 12)
#define GPIO_PG2_13	((32 * 2) + 13)
#define GPIO_PG2_14	((32 * 2) + 14)
#define GPIO_PG2_15	((32 * 2) + 15)
#define GPIO_PG2_16	((32 * 2) + 16)
#define GPIO_PG2_17	((32 * 2) + 17)
#define GPIO_PG2_18	((32 * 2) + 18)
#define GPIO_PG2_19	((32 * 2) + 19)
#define GPIO_PG2_20	((32 * 2) + 20)
#define GPIO_PG2_21	((32 * 2) + 21)
#define GPIO_PG2_22	((32 * 2) + 22)
#define GPIO_PG2_23	((32 * 2) + 23)
#define GPIO_PG2_24	((32 * 2) + 24)
#define GPIO_PG2_25	((32 * 2) + 25)
#define GPIO_PG2_26	((32 * 2) + 26)

#define GPIO_PG3_0	((32 * 3) + 0)
#define GPIO_PG3_1	((32 * 3) + 1)
#define GPIO_PG3_2	((32 * 3) + 2) 
#define GPIO_PG3_3	((32 * 3) + 3)
#define GPIO_PG3_4	((32 * 3) + 4)
#define GPIO_PG3_5	((32 * 3) + 5)
#define GPIO_PG3_6	((32 * 3) + 6)
#define GPIO_PG3_7	((32 * 3) + 7)
#define GPIO_PG3_8	((32 * 3) + 8)
#define GPIO_PG3_9	((32 * 3) + 9)
#define GPIO_PG3_10	((32 * 3) + 10)
#define GPIO_PG3_11	((32 * 3) + 11)
#define GPIO_PG3_12	((32 * 3) + 12)
#define GPIO_PG3_13	((32 * 3) + 13)
#define GPIO_PG3_14	((32 * 3) + 14)
#define GPIO_PG3_15	((32 * 3) + 15)
#define GPIO_PG3_16	((32 * 3) + 16)
#define GPIO_PG3_17	((32 * 3) + 17)
#define GPIO_PG3_18	((32 * 3) + 18)
#define GPIO_PG3_19	((32 * 3) + 19)
#define GPIO_PG3_20	((32 * 3) + 20)
#define GPIO_PG3_21	((32 * 3) + 21)
#define GPIO_PG3_22	((32 * 3) + 22)
#define GPIO_PG3_23	((32 * 3) + 23)
#define GPIO_PG3_24	((32 * 3) + 24)
#define GPIO_PG3_25	((32 * 3) + 25)
#define GPIO_PG3_26	((32 * 3) + 26)
#define GPIO_PG3_27	((32 * 3) + 27)
#define GPIO_PG3_28	((32 * 3) + 28)
#define GPIO_PG3_29	((32 * 3) + 29)
#define GPIO_PG3_30	((32 * 3) + 30)
#define GPIO_PG3_31	((32 * 3) + 31)

#define GPIO_PG4_0	((32 * 4) + 0)
#define GPIO_PG4_1	((32 * 4) + 1)
#define GPIO_PG4_2	((32 * 4) + 2) 
#define GPIO_PG4_3	((32 * 4) + 3)
#define GPIO_PG4_4	((32 * 4) + 4)
#define GPIO_PG4_5	((32 * 4) + 5)
#define GPIO_PG4_6	((32 * 4) + 6)
#define GPIO_PG4_7	((32 * 4) + 7)
#define GPIO_PG4_8	((32 * 4) + 8)
#define GPIO_PG4_9	((32 * 4) + 9)
#define GPIO_PG4_10	((32 * 4) + 10)
#define GPIO_PG4_11	((32 * 4) + 11)
#define GPIO_PG4_12	((32 * 4) + 12)
#define GPIO_PG4_13	((32 * 4) + 13)
#define GPIO_PG4_14	((32 * 4) + 14)
#define GPIO_PG4_15	((32 * 4) + 15)
#define GPIO_PG4_16	((32 * 4) + 16)
#define GPIO_PG4_17	((32 * 4) + 17)
#define GPIO_PG4_18	((32 * 4) + 18)
#define GPIO_PG4_19	((32 * 4) + 19)
#define GPIO_PG4_20	((32 * 4) + 20)
#define GPIO_PG4_21	((32 * 4) + 21)
#define GPIO_PG4_22	((32 * 4) + 22)
#define GPIO_PG4_23	((32 * 4) + 23)
#define GPIO_PG4_24	((32 * 4) + 24)
#define GPIO_PG4_25	((32 * 4) + 25)
#define GPIO_PG4_26	((32 * 4) + 26)
#define GPIO_PG4_27	((32 * 4) + 27)
#define GPIO_PG4_28	((32 * 4) + 28)
#define GPIO_PG4_29	((32 * 4) + 29)
#define GPIO_PG4_30	((32 * 4) + 30)
#define GPIO_PG4_31	((32 * 4) + 31)

#define GPIO_PG5_0	((32 * 5) + 0)
#define GPIO_PG5_1	((32 * 5) + 1)
#define GPIO_PG5_2	((32 * 5) + 2) 
#define GPIO_PG5_3	((32 * 5) + 3)
#define GPIO_PG5_4	((32 * 5) + 4)
#define GPIO_PG5_5	((32 * 5) + 5)
#define GPIO_PG5_6	((32 * 5) + 6)
#define GPIO_PG5_7	((32 * 5) + 7)

#define GPIO_PG6_0	((32 * 6) + 0)
#define GPIO_PG6_1	((32 * 6) + 1)

#define GPIO_INT_0	0
#define GPIO_INT_1	1
#define GPIO_INT_2	2
#define GPIO_INT_3	3


/*
 * The following section defines extra GPIO available to some boards.
 * These GPIO are generally external to the processor (i.e. SPI/I2C
 * expander chips).
 *
 * Note that these defines show all possible GPIO available, however,
 * depending on the actual board configuration, some GPIO are not
 * available for use.
 */
#include <asm/gpio-ip8100rgw.h>

/*
 * Access to the on-chip GPIOs
 */
#define UBICOM32_GPIO_ENABLE(pin)							\
	do {										\
		asm volatile (								\
		"	and.4	 0(%[port]),  0(%[port]), %[mask]\n\t"			\
		"	and.4	 4(%[port]),  4(%[port]), %[mask]\n\t"			\
		"	and.4	 8(%[port]),  8(%[port]), %[mask]\n\t"			\
		"	and.4	12(%[port]), 12(%[port]), %[mask]\n\t"			\
			:								\
			: [port] "a" (UBICOM32_PORT_NUM_TO_GPIO(gpio_bank(pin))->fn_sel),	\
			  [mask] "d" (~gpio_bit(pin))					\
			: "cc"								\
		);									\
	} while (0)

/*
 * There is really no way to "disable" GPIO since we don't know what function we want.
 * We can make it input at the very least.
 */
#define UBICOM32_GPIO_DISABLE(pin) UBICOM32_GPIO_SET_PIN_INPUT(pin)


#define UBICOM32_GPIO_SET_PIN_INPUT(pin)						\
	do {										\
		asm volatile (								\
		"	and.4	(%[port]), (%[port]), %[mask]\n\t"			\
			:								\
			: [port] "a" (&UBICOM32_PORT_NUM_TO_GPIO(gpio_bank(pin))->gpio_ctl),	\
			  [mask] "d" (~gpio_bit(pin))					\
			: "cc", "memory"						\
		);									\
	} while (0)

#define UBICOM32_GPIO_SET_PIN_OUTPUT(pin)						\
	do {										\
		asm volatile (								\
		"	or.4	(%[port]), (%[port]), %[mask]\n\t"			\
			:								\
			: [port] "a" (&UBICOM32_PORT_NUM_TO_GPIO(gpio_bank(pin))->gpio_ctl),	\
			  [mask] "d" (gpio_bit(pin))					\
			: "cc", "memory"						\
		);									\
	} while (0)

#define UBICOM32_GPIO_SET_PIN_TOGGLE(pin)						\
	do {										\
		asm volatile (								\
		"	xor.4	(%[port]), (%[port]), %[mask]\n\t"			\
			:								\
			: [port] "a" (&UBICOM32_PORT_NUM_TO_GPIO(gpio_bank(pin))->gpio_out),	\
			  [mask] "d" (gpio_bit(pin))					\
			: "cc", "memory"						\
		);									\
	} while (0)

#define UBICOM32_GPIO_SET_PIN_HIGH(pin)							\
	do {										\
		asm volatile (								\
		"	or.4	(%[port]), (%[port]), %[mask]\n\t"			\
			:								\
			: [port] "a" (&UBICOM32_PORT_NUM_TO_GPIO(gpio_bank(pin))->gpio_out),	\
			  [mask] "d" (gpio_bit(pin))					\
			: "cc", "memory"						\
		);									\
	} while (0)

#define UBICOM32_GPIO_SET_PIN_LOW(pin)							\
	do {										\
		asm volatile (								\
		"	and.4	(%[port]), (%[port]), %[mask]\n\t"			\
			:								\
			: [port] "a" (&UBICOM32_PORT_NUM_TO_GPIO(gpio_bank(pin))->gpio_out),	\
			  [mask] "d" (~gpio_bit(pin))					\
			: "cc", "memory"						\
		);									\
	} while (0)

#define UBICOM32_GPIO_SET_PIN(pin, val)			\
	do {						\
		if (val)				\
			UBICOM32_GPIO_SET_PIN_HIGH(pin);	\
		else					\
			UBICOM32_GPIO_SET_PIN_LOW(pin);	\
	} while (0)

#define UBICOM32_GPIO_GET_PIN(pin)				\
	(0 != (UBICOM32_PORT_NUM_TO_GPIO(gpio_bank(pin))->gpio_in	\
	 & gpio_bit(pin)))

extern struct ubicom32_gpio_port *ubi_gpio_get_port(unsigned gpio);

extern int __init ubi_gpio_init(void);

#if defined(IP8000)
#define GPIO_INT_EDGE_NONE	0x00
#define GPIO_INT_EDGE_FALLING	0x01
#define GPIO_INT_EDGE_RISING	0x02
#define GPIO_INT_EDGE_ANY	0x03
extern int ubi_gpio_setup_int(unsigned int intr, unsigned int gpio, int mode);

#endif

extern struct ubicom32_gpio_port *ubi_gpio_get_port(unsigned gpio);

extern int __init ubi_gpio_init(void);

#define GPIO_INT_EDGE_NONE	0x00
#define GPIO_INT_EDGE_FALLING	0x01
#define GPIO_INT_EDGE_RISING	0x02
#define GPIO_INT_EDGE_ANY	0x03
extern int ubi_gpio_setup_int(unsigned int intr, unsigned int gpio, int mode);

#endif /* _ASM_UBICOM32_GPIO_H */
