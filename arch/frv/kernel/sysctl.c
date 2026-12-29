// SPDX-License-Identifier: GPL-2.0-or-later
/* sysctl.c: implementation of /proc/sys files relating to FRV specifically
 *
 * Copyright (C) 2004 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */

#include <linux/sysctl.h>
#include <linux/init.h>
#include <linux/irqflags.h>
#include <linux/string.h>
#include <asm/spr-regs.h>

static const char frv_cache_wback[] = "wback";
static const char frv_cache_wthru[] = "wthru";

static void frv_change_dcache_mode(unsigned long newmode)
{
	unsigned long flags, hsr0;

	local_irq_save(flags);

	hsr0 = __get_HSR(0);
	hsr0 &= ~HSR0_DCE;
	__set_HSR(0, hsr0);

	asm volatile("	dcef	@(gr0,gr0),#1	\n"
		     "	membar			\n"
		     : : : "memory"
		     );

	hsr0 = (hsr0 & ~HSR0_CBM) | newmode;
	__set_HSR(0, hsr0);
	hsr0 |= HSR0_DCE;
	__set_HSR(0, hsr0);

	local_irq_restore(flags);
}

/*****************************************************************************/
/*
 * handle requests to dynamically switch the write caching mode delivered by /proc
 */
static int procctl_frv_cachemode(const struct ctl_table *table, int write,
				 void *buffer, size_t *lenp, loff_t *ppos)
{
	char buff[8];
	struct ctl_table tmp = {
		.data	= buff,
		.maxlen	= sizeof(buff),
		.mode	= table->mode,
	};
	int ret;

	if ((__get_HSR(0) & HSR0_CBM) == HSR0_CBM_WRITE_THRU)
		strscpy(buff, frv_cache_wthru);
	else
		strscpy(buff, frv_cache_wback);

	ret = proc_dostring(&tmp, write, buffer, lenp, ppos);
	if (ret || !write)
		return ret;

	/* potential state change */
	if (strcmp(buff, frv_cache_wback) == 0)
		frv_change_dcache_mode(HSR0_CBM_COPY_BACK);
	else if (strcmp(buff, frv_cache_wthru) == 0)
		frv_change_dcache_mode(HSR0_CBM_WRITE_THRU);
	else
		return -EINVAL;

	return 0;
} /* end procctl_frv_cachemode() */

/*
 * FR-V specific sysctls
 */
static const struct ctl_table frv_table[] = {
	{
		.procname	= "cache-mode",
		.mode		= 0644,
		.proc_handler	= procctl_frv_cachemode,
	},
};

static int __init frv_sysctl_init(void)
{
	register_sysctl("frv", frv_table);
	return 0;
}

__initcall(frv_sysctl_init);
