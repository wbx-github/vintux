// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (C) 2017-2023 Kalray Inc.
 * Author(s): Clement Leger
 */

#include <linux/pm.h>
#include <linux/module.h>
#include <linux/mod_devicetable.h>
#include <linux/platform_device.h>

#include <asm/processor.h>

#define SCALL_NUM_EXIT	"0xfff"

static void kvx_scall_poweroff(void)
{
	register int status asm("r0") = 0;

	asm volatile ("scall " SCALL_NUM_EXIT "\n\t;;"
		      : /* out */
		      : "r"(status));

	/*
	 * If the scall returns, this means no higher PL was
	 * listening, so shutdown the system by calling stop
	 */
	kvx_default_power_off();

	unreachable();
}

static int kvx_scall_poweroff_probe(struct platform_device *pdev)
{
	pm_power_off = kvx_scall_poweroff;

	return 0;
}

static void kvx_scall_poweroff_remove(struct platform_device *pdev)
{
	if (pm_power_off == kvx_scall_poweroff)
		pm_power_off = NULL;
}

static const struct of_device_id kvx_scall_poweroff_of_match[] = {
	{ .compatible = "kalray,kvx-scall-poweroff" },
	{}
};

static struct platform_driver kvx_scall_poweroff_driver = {
	.probe = kvx_scall_poweroff_probe,
	.remove = kvx_scall_poweroff_remove,
	.driver = {
		.name = "kvx-scall-poweroff",
		.of_match_table = kvx_scall_poweroff_of_match,
	},
};
module_platform_driver(kvx_scall_poweroff_driver);
