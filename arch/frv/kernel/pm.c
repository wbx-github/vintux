// SPDX-License-Identifier: GPL-2.0
/*
 * FR-V Power Management Routines
 *
 * Copyright (c) 2004 Red Hat, Inc.
 *
 * Based on SA1100 version:
 * Copyright (c) 2001 Cliff Brake <cbrake@accelent.com>
 */

#include <linux/errno.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/irqflags.h>
#include <linux/pm.h>
#include <linux/sysctl.h>

#include <asm/spr-regs.h>
#include <asm/timer-regs.h>
#include <asm/mb86943a.h>

#include "local.h"

/*
 * Debug macros
 */
#define DEBUG

static int pm_do_suspend(void)
{
	local_irq_disable();

	__set_LEDS(0xb1);

	/* go zzz */
	frv_cpu_suspend(pdm_suspend_mode);

	__set_LEDS(0xb2);

	local_irq_enable();

	return 0;
}

static unsigned long __irq_mask;

/*
 * Setup interrupt masks, etc to enable wakeup by power switch
 */
static void __default_power_switch_setup(void)
{
	/* default is to mask all interrupt sources. */
	__irq_mask = *(unsigned long *)0xfeff9820;
	*(unsigned long *)0xfeff9820 = 0xfffe0000;
}

/*
 * Cleanup interrupt masks, etc after wakeup by power switch
 */
static void __default_power_switch_cleanup(void)
{
	*(unsigned long *)0xfeff9820 = __irq_mask;
}

/*
 * Return non-zero if wakeup irq was caused by power switch
 */
static int __default_power_switch_check(void)
{
	return 1;
}

void (*__power_switch_wake_setup)(void) = __default_power_switch_setup;
int  (*__power_switch_wake_check)(void) = __default_power_switch_check;
void (*__power_switch_wake_cleanup)(void) = __default_power_switch_cleanup;

static int pm_do_bus_sleep(void)
{
	local_irq_disable();

	/*
         * Here is where we need some platform-dependent setup
	 * of the interrupt state so that appropriate wakeup
	 * sources are allowed and all others are masked.
	 */
	__power_switch_wake_setup();

	__set_LEDS(0xa1);

	/* go zzz
	 *
	 * This is in a loop in case power switch shares an irq with other
	 * devices. The wake_check() tells us if we need to finish waking
	 * or go back to sleep.
	 */
	do {
		frv_cpu_suspend(HSR0_PDM_BUS_SLEEP);
	} while (__power_switch_wake_check && !__power_switch_wake_check());

	__set_LEDS(0xa2);

	/*
         * Here is where we need some platform-dependent restore
	 * of the interrupt state prior to being called.
	 */
	__power_switch_wake_cleanup();

	local_irq_enable();

	return 0;
}

#ifdef CONFIG_SYSCTL
/*
 * let proc_dointvec() deal with VALUE instead of the variable in the table
 */
static int pm_dointvec(const struct ctl_table *ctl, int write, void *buffer,
		       size_t *lenp, loff_t *fpos, int *value)
{
	struct ctl_table tmp = {
		.data	= value,
		.maxlen	= sizeof(*value),
		.mode	= ctl->mode,
	};

	return proc_dointvec(&tmp, write, buffer, lenp, fpos);
}

/*
 * Send us to sleep.
 */
static int sysctl_pm_do_suspend(const struct ctl_table *ctl, int write,
				void *buffer, size_t *lenp, loff_t *fpos)
{
	int mode = 0;
	int ret;

	ret = pm_dointvec(ctl, write, buffer, lenp, fpos, &mode);
	if (ret || !write)
		return ret;

	switch (mode) {
	case 1:
		return pm_do_suspend();

	case 5:
		return pm_do_bus_sleep();

	default:
		return -EINVAL;
	}
}

static int try_set_cmode(int new_cmode)
{
	if (new_cmode < 0 || new_cmode > 15)
		return -EINVAL;
	if (!(clock_cmodes_permitted & (1<<new_cmode)))
		return -EINVAL;

	/* now change cmode */
	local_irq_disable();
	frv_dma_pause_all();

	frv_change_cmode(new_cmode);

	determine_clocks(0);
	time_divisor_init();

#ifdef DEBUG
	determine_clocks(1);
#endif
	frv_dma_resume_all();
	local_irq_enable();

	return 0;
}


static int cmode_procctl(const struct ctl_table *ctl, int write,
			 void *buffer, size_t *lenp, loff_t *fpos)
{
	int new_cmode = clock_cmode_current;
	int ret;

	ret = pm_dointvec(ctl, write, buffer, lenp, fpos, &new_cmode);
	if (ret || !write)
		return ret;

	return try_set_cmode(new_cmode);
}

static int try_set_p0(int new_p0)
{
	unsigned long flags, psr, clkc;

	if (new_p0 < 0 || new_p0 > 1)
		return -EINVAL;

	local_irq_save(flags);
	psr = __get_PSR();
	__set_PSR(psr & ~PSR_ET);

	frv_dma_pause_all();

	clkc = __get_CLKC();
	if (new_p0)
		clkc |= CLKC_P0;
	else
		clkc &= ~CLKC_P0;
	__set_CLKC(clkc);

	determine_clocks(0);
	time_divisor_init();

#ifdef DEBUG
	determine_clocks(1);
#endif
	frv_dma_resume_all();
	__set_PSR(psr);
	local_irq_restore(flags);
	return 0;
}

static int try_set_cm(int new_cm)
{
	unsigned long flags, psr, clkc;

	if (new_cm < 0 || new_cm > 1)
		return -EINVAL;

	local_irq_save(flags);
	psr = __get_PSR();
	__set_PSR(psr & ~PSR_ET);

	frv_dma_pause_all();

	clkc = __get_CLKC();
	clkc &= ~CLKC_CM;
	clkc |= new_cm;
	__set_CLKC(clkc);

	determine_clocks(0);
	time_divisor_init();

#ifdef DEBUG
	determine_clocks(1);
#endif

	frv_dma_resume_all();
	__set_PSR(psr);
	local_irq_restore(flags);
	return 0;
}

static int p0_procctl(const struct ctl_table *ctl, int write,
		       void *buffer, size_t *lenp, loff_t *fpos)
{
	int new_p0 = clock_p0_current;
	int ret;

	ret = pm_dointvec(ctl, write, buffer, lenp, fpos, &new_p0);
	if (ret || !write)
		return ret;

	return try_set_p0(new_p0);
}

static int cm_procctl(const struct ctl_table *ctl, int write,
		       void *buffer, size_t *lenp, loff_t *fpos)
{
	int new_cm = clock_cm_current;
	int ret;

	ret = pm_dointvec(ctl, write, buffer, lenp, fpos, &new_cm);
	if (ret || !write)
		return ret;

	return try_set_cm(new_cm);
}

static const struct ctl_table pm_table[] = {
	{
		.procname	= "suspend",
		.mode		= 0200,
		.proc_handler	= sysctl_pm_do_suspend,
	},
	{
		.procname	= "cmode",
		.mode		= 0644,
		.proc_handler	= cmode_procctl,
	},
	{
		.procname	= "p0",
		.mode		= 0644,
		.proc_handler	= p0_procctl,
	},
	{
		.procname	= "cm",
		.mode		= 0644,
		.proc_handler	= cm_procctl,
	},
};

/*
 * Initialize power interface
 */
static int __init pm_init(void)
{
	register_sysctl("pm", pm_table);
	return 0;
}

__initcall(pm_init);

#endif
