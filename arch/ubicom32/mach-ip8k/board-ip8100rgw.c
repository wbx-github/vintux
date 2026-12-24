// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/mach-ip8k/board-ip8100rgw.c
 *   Support for the IP8100 RouterGateway evaluation board.
 *
 * This file supports the following boards:
 *	8008-0110 Rev 1.0	IP8K RGW Board
 *
 *	8008-0111 Rev 1.1	IP8K RGW Board
 *
 * (C) Copyright 2010, Ubicom, Inc.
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
 */
#include <linux/gpio.h>
#include <linux/init.h>
#include <linux/input.h>
#include <linux/kernel.h>
#include <linux/platform_device.h>

#include <asm/board.h>
#include <asm/flash.h>
#include <asm/gpio.h>
#include <asm/ubi32-fc.h>
#include <asm/ubicom32.h>
#include <asm/ubicom32input.h>
#include <asm/ubicom32suart.h>

static struct ubicom32input_button ip8100rgw_ubicom32input_buttons[] = {
	{
		.type		= EV_KEY,
		.code		= KEY_WPS_BUTTON,
		.gpio		= GPIO_PG5_1,
		.desc		= "WPS",
		.active_low	= 1,
	},
};

static struct ubicom32input_platform_data ip8100rgw_ubicom32input_data = {
	.buttons	= ip8100rgw_ubicom32input_buttons,
	.nbuttons	= ARRAY_SIZE(ip8100rgw_ubicom32input_buttons),
};

static struct platform_device ip8100rgw_ubicom32input_device = {
	.name	= "ubicom32input",
	.id	= -1,
	.dev	= {
		.platform_data = &ip8100rgw_ubicom32input_data,
	},
};

/* Use the serdes of port RO as UART. */
static struct resource ip8100rgw_ubicom32_suart_resources[] = {
	{
		.start	= IO_PORT_RO,
		.end	= IO_PORT_RO,
		.flags	= IORESOURCE_MEM,
	},
	{
		.start	= RO_SERDES_RX_INT,
		.end	= RO_SERDES_INT,
		.flags	= IORESOURCE_IRQ,
	},
	{
		.start	= 250000000,
		.end	= 250000000,
		.flags	= UBICOM32_SUART_IORESOURCE_CLOCK,
	},
};

static struct platform_device ip8100rgw_ubicom32_suart_device = {
	.name		= "ubicom32suart",
	.id		= -1,
	.num_resources	= ARRAY_SIZE(ip8100rgw_ubicom32_suart_resources),
	.resource	= ip8100rgw_ubicom32_suart_resources,
};

static struct platform_device *ip8100rgw_devices[] __initdata = {
	&ip8100rgw_ubicom32_suart_device,
	&ip8100rgw_ubicom32input_device,
};

/* The NOR flash is selected if the pin is low. */
static void ip8100rgw_nor_select(void *appdata)
{
	gpio_set_value(GPIO_PG5_2, 0);
}

static void __init ip8100rgw_add_flash(void)
{
	struct ubicom32fc_platform_data nor = {
		.select		= ubicom32_flash_select,
		.unselect	= ubicom32_flash_unselect,
	};

	ubicom32_flash_init();

	if (gpio_request_one(GPIO_PG5_2, GPIOF_OUT_INIT_LOW, "FLASH SEL"))
		pr_err("%s: Could not request FLASH_SEL\n", __func__);

	nor.appdata = ubicom32_flash_alloc(ip8100rgw_nor_select, NULL, NULL);
	if (nor.appdata)
		ubicom32_flash_add("ubicom32fc", 0, &nor, sizeof(nor));
}

/*
 * The disk of the My Net N900 Central is behind a USB to SATA bridge at the
 * internal USB port, the bridge has its own power switch.
 */
static void __init ip8100rgw_usb_power_on(void)
{
	if (gpio_request_one(GPIO_PG4_7, GPIOF_OUT_INIT_HIGH, "SATA bridge power"))
		pr_warn("%s: no GPIO for the SATA bridge\n", __func__);
	if (gpio_request_one(GPIO_PG4_21, GPIOF_OUT_INIT_HIGH, "USB VBUS power"))
		pr_warn("%s: no GPIO for USB VBUS\n", __func__);
}

static int __init ip8100rgw_init(void)
{
	board_init();
	ubi_gpio_init();
	ip8100rgw_add_flash();
	if (IS_ENABLED(CONFIG_USB_DWC2))
		ip8100rgw_usb_power_on();

	return platform_add_devices(ip8100rgw_devices,
				    ARRAY_SIZE(ip8100rgw_devices));
}
arch_initcall(ip8100rgw_init);
