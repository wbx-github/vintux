// SPDX-License-Identifier: GPL-2.0+
/*
 * drivers/watchdog/ubi32_wdt.c
 *   Ubicom32 Watchdog Driver
 *
 * Originally based on softdog.c
 * Copyright 2006-2007 Analog Devices Inc.
 * Copyright 2006-2007 Michele d'Amico
 * Copyright 1996 Alan Cox <alan@lxorguk.ukuu.org.uk>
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

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/watchdog.h>

#include <asm/ubicom32.h>

#define WATCHDOG_TIMEOUT	20	/* seconds */

static unsigned int timeout;
module_param(timeout, uint, 0);
MODULE_PARM_DESC(timeout, "Watchdog timeout in seconds (default="
		 __MODULE_STRING(WATCHDOG_TIMEOUT) ")");

static bool nowayout = WATCHDOG_NOWAYOUT;
module_param(nowayout, bool, 0);
MODULE_PARM_DESC(nowayout, "Watchdog cannot be stopped once started (default="
		 __MODULE_STRING(WATCHDOG_NOWAYOUT) ")");

/*
 * The registers are protected by a key.  The timer is free running, the chip is
 * reset when it reaches wdcom.
 */
static void ubi32_wdt_set(unsigned int seconds)
{
	UBICOM32_IO_TIMER->wdcom = UBICOM32_IO_TIMER->mptval +
				   GEN_CLK_MPT_FREQ * seconds;
}

static int ubi32_wdt_ping(struct watchdog_device *wdd)
{
	unsigned long flags;

	local_irq_save(flags);
	UBICOM32_IO_TIMER->tkey = TIMER_TKEYVAL;
	ubi32_wdt_set(wdd->timeout);
	UBICOM32_IO_TIMER->tkey = 0;
	local_irq_restore(flags);
	return 0;
}

static int ubi32_wdt_start(struct watchdog_device *wdd)
{
	unsigned long flags;

	local_irq_save(flags);
	UBICOM32_IO_TIMER->tkey = TIMER_TKEYVAL;
	ubi32_wdt_set(wdd->timeout);
	UBICOM32_IO_TIMER->wdcfg = ~TIMER_WATCHDOG_DISABLE;
	UBICOM32_IO_TIMER->tkey = 0;
	local_irq_restore(flags);
	return 0;
}

static int ubi32_wdt_stop(struct watchdog_device *wdd)
{
	unsigned long flags;

	local_irq_save(flags);
	UBICOM32_IO_TIMER->tkey = TIMER_TKEYVAL;
	UBICOM32_IO_TIMER->wdcfg = TIMER_WATCHDOG_DISABLE;
	UBICOM32_IO_TIMER->tkey = 0;
	local_irq_restore(flags);
	return 0;
}

static unsigned int ubi32_wdt_get_timeleft(struct watchdog_device *wdd)
{
	unsigned long flags;
	s32 left;

	local_irq_save(flags);
	UBICOM32_IO_TIMER->tkey = TIMER_TKEYVAL;
	left = UBICOM32_IO_TIMER->wdcom - UBICOM32_IO_TIMER->mptval;
	UBICOM32_IO_TIMER->tkey = 0;
	local_irq_restore(flags);

	return left > 0 ? left / GEN_CLK_MPT_FREQ : 0;
}

static const struct watchdog_info ubi32_wdt_info = {
	.identity	= "Ubicom32 Watchdog",
	.options	= WDIOF_SETTIMEOUT | WDIOF_KEEPALIVEPING |
			  WDIOF_MAGICCLOSE,
};

static const struct watchdog_ops ubi32_wdt_ops = {
	.owner		= THIS_MODULE,
	.start		= ubi32_wdt_start,
	.stop		= ubi32_wdt_stop,
	.ping		= ubi32_wdt_ping,
	.get_timeleft	= ubi32_wdt_get_timeleft,
};

static struct watchdog_device ubi32_wdt = {
	.info		= &ubi32_wdt_info,
	.ops		= &ubi32_wdt_ops,
	.timeout	= WATCHDOG_TIMEOUT,
	.min_timeout	= 1,
	.max_timeout	= S32_MAX / GEN_CLK_MPT_FREQ,
};

static int __init ubi32_wdt_init(void)
{
	watchdog_init_timeout(&ubi32_wdt, timeout, NULL);
	watchdog_set_nowayout(&ubi32_wdt, nowayout);
	watchdog_stop_on_reboot(&ubi32_wdt);
	return watchdog_register_device(&ubi32_wdt);
}
module_init(ubi32_wdt_init);

static void __exit ubi32_wdt_exit(void)
{
	watchdog_unregister_device(&ubi32_wdt);
}
module_exit(ubi32_wdt_exit);

MODULE_AUTHOR("Sol Kavy<sol@ubicom.com>");
MODULE_DESCRIPTION("Ubicom32 Watchdog Device Driver");
MODULE_LICENSE("GPL");
