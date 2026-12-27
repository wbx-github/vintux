// SPDX-License-Identifier: GPL-2.0
/*
 * Arcturus Networks uCbootloader system calls.
 *
 * Based on the uCbootstrap support in the Arcturus uClinux distribution,
 * Copyright (c) 2001-2015 Arcturus Networks Inc.
 */

#include <linux/console.h>
#include <linux/etherdevice.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/irqflags.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <asm/coldfire.h>
#include <asm/mcfsim.h>
#include <asm/mcfuart.h>
#include <asm/ucbootstrap.h>

/*
 * The bootloader saves the registers in a static area and switches to its
 * own stack, so the calls must not nest. It saves only the lower half of
 * %a0 but restores all of it, so %a0 is lost.
 */
static long ucboot_call(long nr, long arg)
{
	unsigned long flags;
	long res;

	local_irq_save(flags);
	{
		register long d0 asm("d0") = nr;
		register long d1 asm("d1") = arg;

		asm volatile ("trap #2"
			      : "+d" (d0)
			      : "d" (d1)
			      : "cc", "memory", "a0");
		res = d0;
	}
	local_irq_restore(flags);

	return res;
}

static void *ucboot_call_ptr(long nr, long arg)
{
	unsigned long res = ucboot_call(nr, arg);

	/* errors are returned as -1 .. -64 */
	return res >= (unsigned long)-64 ? NULL : (void *)res;
}

const char *ucboot_getenv(const char *name)
{
	return ucboot_call_ptr(UCBOOT_GETBENV, (long)name);
}

void ucboot_setpmask(unsigned int mask)
{
	ucboot_call(UCBOOT_SETPMASK, mask);
}

bool ucboot_get_hwaddr(int port, u8 *mac)
{
	const u8 *p = ucboot_call_ptr(UCBOOT_GETHWADDR, port);

	if (!p || !is_valid_ether_addr(p))
		return false;

	memcpy(mac, p, ETH_ALEN);
	return true;
}

/* Build the command line from CONSOLE, CONSOLE_SPEED and KERNEL_ARGS[1]. */
void __init ucboot_init_cmdline(char *commandp, int size)
{
	static const char * const args[] __initconst = {
		"KERNEL_ARGS", "KERNEL_ARGS1",
	};
	const char *p;
	int i, len = 0;

	commandp[0] = 0;

	p = ucboot_getenv("CONSOLE");
	if (p) {
		len += scnprintf(commandp + len, size - len, "console=%s", p);
		p = ucboot_getenv("CONSOLE_SPEED");
		if (p)
			len += scnprintf(commandp + len, size - len, ",%s", p);
	}

	for (i = 0; i < ARRAY_SIZE(args); i++) {
		p = ucboot_getenv(args[i]);
		if (p)
			len += scnprintf(commandp + len, size - len, "%s%s",
					 len ? " " : "", p);
	}
}

/*
 * Boot console on UART0, which the bootloader has already set up. It is
 * replaced when the serial driver registers the real console.
 */
static void ucboot_putc(char c)
{
	int i;

	for (i = 0; i < 0x10000; i++)
		if (__raw_readb(MCFUART_BASE0 + MCFUART_USR) &
		    MCFUART_USR_TXREADY)
			break;
	__raw_writeb(c, MCFUART_BASE0 + MCFUART_UTB);
}

static void ucboot_console_write(struct console *con, const char *s,
				 unsigned int n)
{
	while (n--) {
		if (*s == '\n')
			ucboot_putc('\r');
		ucboot_putc(*s++);
	}
}

static struct console ucboot_console = {
	.name	= "ucboot",
	.write	= ucboot_console_write,
	.flags	= CON_PRINTBUFFER | CON_BOOT | CON_ANYTIME,
	.index	= -1,
};

void __init ucboot_init_console(void)
{
	register_console(&ucboot_console);
}
