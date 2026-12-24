// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/mach-common/ubi32-gpio.c
 *   Ubicom gpio driver
 *
 * (C) Copyright 2009, Ubicom, Inc.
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

#include <linux/errno.h>
#include <linux/gpio/driver.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/string.h>

#include <asm/devtree.h>
#include <asm/gpio.h>
#include <asm/ubicom32.h>

struct gpionode {
	struct devtree_node dn;
	const u32 nport;	/* number of gpio port */
	const u32 *port;	/* pins used by the other threads */
};

/* pins that are not available */
static u32 reserved_gpio_map[NUM_GPIO_PORT];

struct ubicom32_gpio_port *ubi_gpio_get_port(unsigned gpio)
{
	if (gpio_bank(gpio) >= NUM_GPIO_PORT)
		return NULL;
	return UBICOM32_PORT_NUM_TO_GPIO(gpio_bank(gpio));
}
EXPORT_SYMBOL(ubi_gpio_get_port);

static int ubi_gpio_request(struct gpio_chip *chip, unsigned int gpio)
{
	unsigned long flags;

	if (reserved_gpio_map[gpio_bank(gpio)] & gpio_bit(gpio)) {
		pr_err("ubi-gpio: GPIO %d is already reserved!\n", gpio);
		return -EBUSY;
	}

	local_irq_save(flags);
	UBICOM32_GPIO_ENABLE(gpio);
	local_irq_restore(flags);
	return 0;
}

static void ubi_gpio_free(struct gpio_chip *chip, unsigned int gpio)
{
	unsigned long flags;

	local_irq_save(flags);
	UBICOM32_GPIO_DISABLE(gpio);
	local_irq_restore(flags);
}

static int ubi_gpio_get_direction(struct gpio_chip *chip, unsigned int gpio)
{
	if (UBICOM32_PORT_NUM_TO_GPIO(gpio_bank(gpio))->gpio_ctl & gpio_bit(gpio))
		return GPIO_LINE_DIRECTION_OUT;
	return GPIO_LINE_DIRECTION_IN;
}

static int ubi_gpio_direction_input(struct gpio_chip *chip, unsigned int gpio)
{
	unsigned long flags;

	local_irq_save(flags);
	UBICOM32_GPIO_ENABLE(gpio);
	UBICOM32_GPIO_SET_PIN_INPUT(gpio);
	local_irq_restore(flags);
	return 0;
}

static int ubi_gpio_get_value(struct gpio_chip *chip, unsigned int gpio)
{
	return UBICOM32_GPIO_GET_PIN(gpio);
}

static int ubi_gpio_set_value(struct gpio_chip *chip, unsigned int gpio,
			      int value)
{
	unsigned long flags;

	local_irq_save(flags);
	UBICOM32_GPIO_SET_PIN(gpio, value);
	local_irq_restore(flags);
	return 0;
}

static int ubi_gpio_direction_output(struct gpio_chip *chip, unsigned int gpio,
				     int value)
{
	unsigned long flags;

	local_irq_save(flags);
	UBICOM32_GPIO_ENABLE(gpio);
	UBICOM32_GPIO_SET_PIN(gpio, value);
	UBICOM32_GPIO_SET_PIN_OUTPUT(gpio);
	local_irq_restore(flags);
	return 0;
}

static struct gpio_chip ubi_gpio_chip = {
	.label			= "ubi_gpio",
	.owner			= THIS_MODULE,
	.request		= ubi_gpio_request,
	.free			= ubi_gpio_free,
	.get_direction		= ubi_gpio_get_direction,
	.direction_input	= ubi_gpio_direction_input,
	.direction_output	= ubi_gpio_direction_output,
	.get			= ubi_gpio_get_value,
	.set			= ubi_gpio_set_value,
	.base			= 0,
	.ngpio			= MAX_UBICOM_ONCHIP_GPIO,
};

int __init ubi_gpio_init(void)
{
	struct gpionode *gn;
	int k;

	pr_info("Ubicom GPIO Controller\n");

	gn = (struct gpionode *)devtree_find_node("gpio");
	if (gn) {
		BUG_ON(gn->nport != NUM_GPIO_PORT);
		for (k = 0; k < gn->nport; k++)
			reserved_gpio_map[k] = gn->port[k];
	}

	return gpiochip_add_data(&ubi_gpio_chip, NULL);
}
