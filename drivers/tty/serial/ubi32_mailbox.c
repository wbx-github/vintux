// SPDX-License-Identifier: GPL-2.0+
/*
 * drivers/serial/ubi32_mailbox.c
 * 	Ubicom32 On-Chip Mailbox Driver
 *
 * (C) Copyright 2011, Ubicom, Inc.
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
#include <linux/console.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/serial_core.h>
#include <linux/sysrq.h>
#include <linux/tty.h>
#include <linux/tty_flip.h>

#include <asm/ubicom32.h>

#define UBI32_MAILBOX_NAME	"ttyUM"
#define UBI32_MAILBOX_MAJOR	207
#define UBI32_MAILBOX_MINOR	64
#define UBI32_MAILBOX_PORT	1235	/* there is no entry in serial_core.h */

/* give up if there is no debugger that reads the characters */
#define UBI32_MAILBOX_ATTEMPTS	1000000
#define UBI32_MAILBOX_TIMEOUTS	5

struct ubi32_mailbox_reg {
	volatile u32 in;
	volatile u32 out;
	volatile u32 status;
};

#define MBOX	((struct ubi32_mailbox_reg *)ISD_MAILBOX_BASE)

static struct uart_port ubi32_mailbox_port;
static int ubi32_mailbox_timeouts;

static void ubi32_mailbox_putchar(struct uart_port *port, unsigned char ch)
{
	int i;

	if (ubi32_mailbox_timeouts < UBI32_MAILBOX_TIMEOUTS) {
		for (i = 0; i < UBI32_MAILBOX_ATTEMPTS; i++) {
			if (MBOX->status & ISD_MAILBOX_STATUS_OUT_EMPTY)
				break;
		}
		if (i == UBI32_MAILBOX_ATTEMPTS)
			ubi32_mailbox_timeouts++;
	}
	MBOX->out = ch;
}

static void ubi32_mailbox_start_tx(struct uart_port *port)
{
	u8 ch;

	uart_port_tx(port, ch, true, ubi32_mailbox_putchar(port, ch));
}

static irqreturn_t ubi32_mailbox_isr(int irq, void *dev_id)
{
	struct uart_port *port = dev_id;

	uart_port_lock(port);
	while (!(MBOX->status & ISD_MAILBOX_STATUS_IN_EMPTY)) {
		u8 ch = MBOX->in;

		/* sent by the debugger to poll the target */
		if (ch == 0xff)
			break;
		port->icount.rx++;
		if (uart_handle_sysrq_char(port, ch))
			continue;
		tty_insert_flip_char(&port->state->port, ch, TTY_NORMAL);
	}
	uart_port_unlock(port);
	tty_flip_buffer_push(&port->state->port);
	return IRQ_HANDLED;
}

static void ubi32_mailbox_nop(struct uart_port *port)
{
}

static unsigned int ubi32_mailbox_tx_empty(struct uart_port *port)
{
	return TIOCSER_TEMT;
}

static unsigned int ubi32_mailbox_get_mctrl(struct uart_port *port)
{
	return TIOCM_CTS | TIOCM_DSR | TIOCM_CAR;
}

static void ubi32_mailbox_set_mctrl(struct uart_port *port, unsigned int mctrl)
{
}

static int ubi32_mailbox_startup(struct uart_port *port)
{
	return request_irq(port->irq, ubi32_mailbox_isr, 0, "ubi32_mailbox",
			   port);
}

static void ubi32_mailbox_shutdown(struct uart_port *port)
{
	free_irq(port->irq, port);
}

static void ubi32_mailbox_set_termios(struct uart_port *port,
				      struct ktermios *termios,
				      const struct ktermios *old)
{
	unsigned int baud = uart_get_baud_rate(port, termios, old, 0, 460800);

	uart_update_timeout(port, termios->c_cflag, baud);
}

static const char *ubi32_mailbox_type(struct uart_port *port)
{
	return port->type == UBI32_MAILBOX_PORT ? "ubi32_mailbox" : NULL;
}

static int ubi32_mailbox_request_port(struct uart_port *port)
{
	return 0;
}

static void ubi32_mailbox_config_port(struct uart_port *port, int flags)
{
	if (flags & UART_CONFIG_TYPE)
		port->type = UBI32_MAILBOX_PORT;
}

static const struct uart_ops ubi32_mailbox_pops = {
	.tx_empty	= ubi32_mailbox_tx_empty,
	.set_mctrl	= ubi32_mailbox_set_mctrl,
	.get_mctrl	= ubi32_mailbox_get_mctrl,
	.stop_tx	= ubi32_mailbox_nop,
	.start_tx	= ubi32_mailbox_start_tx,
	.stop_rx	= ubi32_mailbox_nop,
	.startup	= ubi32_mailbox_startup,
	.shutdown	= ubi32_mailbox_shutdown,
	.set_termios	= ubi32_mailbox_set_termios,
	.type		= ubi32_mailbox_type,
	.release_port	= ubi32_mailbox_nop,
	.request_port	= ubi32_mailbox_request_port,
	.config_port	= ubi32_mailbox_config_port,
};

static struct uart_port ubi32_mailbox_port = {
	.fifosize	= 4,
	.ops		= &ubi32_mailbox_pops,
	.iotype		= UPIO_MEM,
	.membase	= (void __iomem *)ISD_MAILBOX_BASE,
	.mapbase	= ISD_MAILBOX_BASE,
	.irq		= ISD_MAILBOX_INT,
	.uartclk	= 16 * 115200,
	.flags		= UPF_BOOT_AUTOCONF,
};

#ifdef CONFIG_SERIAL_UBI32_MAILBOX_CONSOLE
static struct uart_driver ubi32_mailbox_driver;

static void ubi32_mailbox_console_write(struct console *co, const char *s,
					unsigned int count)
{
	unsigned long flags;

	uart_port_lock_irqsave(&ubi32_mailbox_port, &flags);
	uart_console_write(&ubi32_mailbox_port, s, count, ubi32_mailbox_putchar);
	uart_port_unlock_irqrestore(&ubi32_mailbox_port, flags);
}

static int __init ubi32_mailbox_console_setup(struct console *co, char *options)
{
	return uart_set_options(&ubi32_mailbox_port, co, 115200, 'n', 8, 'n');
}

static struct console ubi32_mailbox_console = {
	.name		= UBI32_MAILBOX_NAME,
	.write		= ubi32_mailbox_console_write,
	.device		= uart_console_device,
	.setup		= ubi32_mailbox_console_setup,
	.flags		= CON_PRINTBUFFER,
	.index		= -1,
	.data		= &ubi32_mailbox_driver,
};

static int __init ubi32_mailbox_console_init(void)
{
	register_console(&ubi32_mailbox_console);
	return 0;
}
console_initcall(ubi32_mailbox_console_init);

#define UBI32_MAILBOX_CONSOLE	(&ubi32_mailbox_console)
#else
#define UBI32_MAILBOX_CONSOLE	NULL
#endif

static struct uart_driver ubi32_mailbox_driver = {
	.owner		= THIS_MODULE,
	.driver_name	= "ubi32_mailbox",
	.dev_name	= UBI32_MAILBOX_NAME,
	.major		= UBI32_MAILBOX_MAJOR,
	.minor		= UBI32_MAILBOX_MINOR,
	.nr		= 1,
	.cons		= UBI32_MAILBOX_CONSOLE,
};

static int __init ubi32_mailbox_init(void)
{
	struct platform_device *pdev;
	int ret;

	pr_info("Serial: Ubicom32 mailbox serial driver.\n");

	/* the serial core needs a parent device */
	pdev = platform_device_register_simple("ubi32-mbox", -1, NULL, 0);
	if (IS_ERR(pdev))
		return PTR_ERR(pdev);
	ubi32_mailbox_port.dev = &pdev->dev;

	ret = uart_register_driver(&ubi32_mailbox_driver);
	if (ret)
		return ret;

	ret = uart_add_one_port(&ubi32_mailbox_driver, &ubi32_mailbox_port);
	if (ret)
		uart_unregister_driver(&ubi32_mailbox_driver);
	return ret;
}
device_initcall(ubi32_mailbox_init);

MODULE_DESCRIPTION("Ubicom mailbox serial port driver");
MODULE_LICENSE("GPL");
MODULE_ALIAS_CHARDEV_MAJOR(UBI32_MAILBOX_MAJOR);
