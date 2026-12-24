// SPDX-License-Identifier: GPL-2.0
#include <linux/clocksource.h>
#include <linux/init.h>
#include <linux/of_clk.h>
#include <linux/time.h>

void __init time_init(void)
{
	of_clk_init(NULL);
	timer_probe();
}
