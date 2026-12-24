// SPDX-License-Identifier: GPL-2.0+
/*
 * drivers/serial/ubi32_serdes.c
 *   Ubicom32 On-Chip Serial Driver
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
#include <linux/console.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/serial_core.h>
#include <linux/sysrq.h>
#include <linux/tty.h>
#include <linux/tty_flip.h>

#include <asm/ubicom32.h>
#include <asm/ubicom32suart.h>

#define DRIVER_NAME		"ubicom32suart"

#define SERIAL_UBICOM_PIN_RXD	((1 << 0) << 8)
#define SERIAL_UBICOM_PIN_TXD	((1 << 6) << 8)
#define SERIAL_UBICOM_CTL0	0x8a300000
#define SERIAL_UBICOM_CTL1	0x00000009

#define UBI32_SERDES_NAME	"ttyUS"
#define UBI32_SERDES_MAJOR	206
#define UBI32_SERDES_MINOR	64
#define PORT_UBI32_SERDES	1234	/* there is no entry in serial_core.h */

#define SERDES_RX_INTS		(IO_PORTX_INT_SERDES_RXBF | IO_PORTX_INT_FIFO_RX_OF)

/*
 * There is one port.  The console is needed before the platform devices exist,
 * so start with the values of the IP8100 board.  They can be changed with
 * serdes=<base>,<irq>,<clock>[,<baud>].  The resources of the platform device
 * replace these values later, the boards are known to use a command line with
 * a wrong interrupt number.
 */
static struct uart_port ubi32_serdes_port;
static int ubi32_serdes_default_baud_rate = 115200;

static inline struct ubicom32_io_port *to_io_port(struct uart_port *port)
{
	return (struct ubicom32_io_port *)port->membase;
}

static void ubi32_serdes_put_char(struct ubicom32_io_port *io_port, u8 c)
{
	io_port->int_clr = IO_PORTX_INT_SERDES_TXBE;

	/* fixed data format: start bit, 8 data bits, stop bits */
	io_port->ctl2 = 0x0000fe00 | (c << 1);
	io_port->int_set = IO_PORTX_INT_SERDES_TXBUF_VALID;
}

static void ubi32_serdes_set_baud(struct uart_port *port, int baud)
{
	to_io_port(port)->ctl0 = SERIAL_UBICOM_CTL0 |
				 ((port->uartclk / (16 * baud)) - 1);
}

static void ubi32_serdes_hw_init(struct uart_port *port, int baud)
{
	struct ubicom32_io_port *io_port = to_io_port(port);
	volatile u32 *clk_dis = (u32 *)(GENERAL_CFG_BASE + GEN_CLK_IO_DISABLE);
	volatile u32 *clk_sel = (u32 *)(GENERAL_CFG_BASE + GEN_CLK_IO_SELECT);
	struct ubicom32_gpio_port *gpio_port;
	bool first = (unsigned long)port->membase == IO_PORT_RO;

	/* Put all functions into reset, select the serdes. */
	io_port->function =
		IO_FUNC_FUNCTION_RESET(1) | IO_FUNC_FUNCTION_RESET(2) |
		IO_FUNC_FUNCTION_RESET(3) | IO_FUNC_FUNCTION_RESET(4) |
		IO_PORTX_FUNC_SERDES;

	ubi32_serdes_set_baud(port, baud);
	io_port->ctl1 = SERIAL_UBICOM_CTL1;
	io_port->int_mask = 0;

	*clk_dis &= first ? ~GEN_CLK_DISABLE_SERDES0 : ~GEN_CLK_DISABLE_SERDES1;
	if (port->uartclk == 250000000) {
		*clk_sel |= 1 << 29;
		*clk_sel |= first ? (1 << 16) : (1 << 17);
	} else {
		*clk_sel &= ~(1 << 29);
		*clk_sel &= first ? ~(1 << 16) : ~(1 << 17);
	}

	gpio_port = UBICOM32_GPIO_PORT(first ? IO_PORT_PG4 : IO_PORT_PG3);
	gpio_port->gpio_ctl &= ~SERIAL_UBICOM_PIN_RXD;
	gpio_port->gpio_ctl |= SERIAL_UBICOM_PIN_TXD;
	gpio_port->fn_sel[2] |= SERIAL_UBICOM_PIN_RXD | SERIAL_UBICOM_PIN_TXD;

	io_port->int_set = IO_PORTX_INT_FIFO_RX_RESET;
	io_port->fifo_watermark = IO_PORTX_FUNC_FIFO_RX_WM(1);
	io_port->function &= ~(IO_FUNC_FUNCTION_RESET(IO_PORTX_FUNC_SERDES));
}

static void ubi32_serdes_receive(struct uart_port *port)
{
	struct ubicom32_io_port *io_port = to_io_port(port);
	unsigned int stat = io_port->int_status;
	unsigned int nchars;

	if (!(stat & SERDES_RX_INTS))
		return;

	if (stat & IO_PORTX_INT_FIFO_RX_OF) {
		port->icount.overrun++;
		io_port->int_clr = IO_PORTX_INT_FIFO_RX_OF;
	}

	/* Clear the bit first, a new character sets it again. */
	io_port->int_clr = IO_PORTX_INT_SERDES_RXBF;

	for (nchars = io_port->fifo_level & 0xffff; nchars; nchars--) {
		u8 ch = io_port->rx_fifo;

		port->icount.rx++;
		if (uart_handle_sysrq_char(port, ch))
			continue;
		uart_insert_char(port, stat & port->read_status_mask,
				 IO_PORTX_INT_FIFO_RX_OF, ch, TTY_NORMAL);
		stat &= ~IO_PORTX_INT_FIFO_RX_OF;
	}
}

static void ubi32_serdes_stop_tx(struct uart_port *port)
{
	to_io_port(port)->int_mask &= ~IO_PORTX_INT_SERDES_TXBE;
}

static void ubi32_serdes_start_tx(struct uart_port *port)
{
	to_io_port(port)->int_mask |= IO_PORTX_INT_SERDES_TXBE;
}

static void ubi32_serdes_transmit(struct uart_port *port)
{
	struct ubicom32_io_port *io_port = to_io_port(port);
	u8 ch;

	if (!(io_port->int_mask & IO_PORTX_INT_SERDES_TXBE))
		return;

	uart_port_tx(port, ch,
		     io_port->int_status & IO_PORTX_INT_SERDES_TXBE,
		     ubi32_serdes_put_char(io_port, ch));
}

static void ubi32_serdes_stop_rx(struct uart_port *port)
{
	to_io_port(port)->int_mask &= ~IO_PORTX_INT_SERDES_RXBF;
}

static irqreturn_t ubi32_serdes_isr(int irq, void *dev_id)
{
	struct uart_port *port = dev_id;

	uart_port_lock(port);
	ubi32_serdes_receive(port);
	ubi32_serdes_transmit(port);
	uart_port_unlock(port);

	tty_flip_buffer_push(&port->state->port);
	return IRQ_HANDLED;
}

static unsigned int ubi32_serdes_tx_empty(struct uart_port *port)
{
	return to_io_port(port)->int_status & IO_PORTX_INT_SERDES_TXBE ?
		TIOCSER_TEMT : 0;
}

static unsigned int ubi32_serdes_get_mctrl(struct uart_port *port)
{
	return TIOCM_CTS | TIOCM_DSR | TIOCM_CAR;
}

static void ubi32_serdes_set_mctrl(struct uart_port *port, unsigned int mctrl)
{
}

/* The receiver and the transmitter have interrupts of their own. */
static int ubi32_serdes_startup(struct uart_port *port)
{
	struct ubicom32_io_port *io_port = to_io_port(port);
	int ret;

	ret = request_irq(port->irq, ubi32_serdes_isr, 0, "ubi32_serdes_rx",
			  port);
	if (ret)
		return ret;
	ret = request_irq(port->irq + 1, ubi32_serdes_isr, 0, "ubi32_serdes",
			  port);
	if (ret) {
		free_irq(port->irq, port);
		return ret;
	}

	io_port->int_set = IO_PORTX_INT_FIFO_RX_RESET;
	io_port->int_clr = IO_PORTX_INT_SERDES_RXBF | IO_PORTX_INT_FIFO_RX_OF |
			   IO_PORTX_INT_FIFO_RX_WM;
	io_port->int_mask = IO_PORTX_INT_SERDES_RXBF;
	return 0;
}

static void ubi32_serdes_shutdown(struct uart_port *port)
{
	to_io_port(port)->int_mask = 0;
	free_irq(port->irq + 1, port);
	free_irq(port->irq, port);
}

static void ubi32_serdes_set_termios(struct uart_port *port,
				     struct ktermios *termios,
				     const struct ktermios *old)
{
	unsigned int baud = uart_get_baud_rate(port, termios, old, 0, 460800);
	unsigned long flags;

	/* only 8n1 is supported */
	termios->c_cflag &= ~(CSIZE | PARENB | CSTOPB | CRTSCTS);
	termios->c_cflag |= CS8;

	uart_port_lock_irqsave(port, &flags);
	port->read_status_mask = SERDES_RX_INTS;
	port->ignore_status_mask = 0;
	if (termios->c_iflag & IGNPAR)
		port->ignore_status_mask |= IO_PORTX_INT_FIFO_RX_OF;
	if ((termios->c_cflag & CREAD) == 0)
		port->ignore_status_mask |= SERDES_RX_INTS;

	uart_update_timeout(port, termios->c_cflag, baud);
	ubi32_serdes_set_baud(port, baud);
	uart_port_unlock_irqrestore(port, flags);
}

static const char *ubi32_serdes_type(struct uart_port *port)
{
	return port->type == PORT_UBI32_SERDES ? "UBI32_SERDES" : NULL;
}

static void ubi32_serdes_release_port(struct uart_port *port)
{
}

static int ubi32_serdes_request_port(struct uart_port *port)
{
	return 0;
}

static void ubi32_serdes_config_port(struct uart_port *port, int flags)
{
	if (flags & UART_CONFIG_TYPE)
		port->type = PORT_UBI32_SERDES;
}

static const struct uart_ops ubi32_serdes_pops = {
	.tx_empty	= ubi32_serdes_tx_empty,
	.set_mctrl	= ubi32_serdes_set_mctrl,
	.get_mctrl	= ubi32_serdes_get_mctrl,
	.stop_tx	= ubi32_serdes_stop_tx,
	.start_tx	= ubi32_serdes_start_tx,
	.stop_rx	= ubi32_serdes_stop_rx,
	.startup	= ubi32_serdes_startup,
	.shutdown	= ubi32_serdes_shutdown,
	.set_termios	= ubi32_serdes_set_termios,
	.type		= ubi32_serdes_type,
	.release_port	= ubi32_serdes_release_port,
	.request_port	= ubi32_serdes_request_port,
	.config_port	= ubi32_serdes_config_port,
};

static struct uart_port ubi32_serdes_port = {
	.ops		= &ubi32_serdes_pops,
	.iotype		= UPIO_MEM,
	.membase	= (void __iomem *)IO_PORT_RO,
	.mapbase	= IO_PORT_RO,
	.irq		= RO_SERDES_RX_INT,
	.uartclk	= 250000000,
	.fifosize	= 1,
	.flags		= UPF_BOOT_AUTOCONF,
};

static int __init ubi32_serdes_setup(char *str)
{
	int ints[5];

	get_options(str, ARRAY_SIZE(ints), ints);
	if (ints[0] >= 1) {
		ubi32_serdes_port.membase = (void __iomem *)ints[1];
		ubi32_serdes_port.mapbase = ints[1];
	}
	if (ints[0] >= 2)
		ubi32_serdes_port.irq = ints[2];
	if (ints[0] >= 3)
		ubi32_serdes_port.uartclk = ints[3];
	if (ints[0] >= 4)
		ubi32_serdes_default_baud_rate = ints[4];
	return 1;
}
__setup("serdes=", ubi32_serdes_setup);

#ifdef CONFIG_SERIAL_UBI32_SERDES_CONSOLE
static struct uart_driver ubi32_serdes_reg;

static void ubi32_serdes_console_putchar(struct uart_port *port,
					 unsigned char ch)
{
	struct ubicom32_io_port *io_port = to_io_port(port);

	while (!(io_port->int_status & IO_PORTX_INT_SERDES_TXBE))
		cpu_relax();
	ubi32_serdes_put_char(io_port, ch);
}

static void ubi32_serdes_console_write(struct console *co, const char *s,
				       unsigned int count)
{
	struct uart_port *port = &ubi32_serdes_port;
	unsigned long flags;
	int locked = 1;

	if (oops_in_progress)
		locked = uart_port_trylock_irqsave(port, &flags);
	else
		uart_port_lock_irqsave(port, &flags);

	uart_console_write(port, s, count, ubi32_serdes_console_putchar);

	if (locked)
		uart_port_unlock_irqrestore(port, flags);
}

static int __init ubi32_serdes_console_setup(struct console *co, char *options)
{
	int baud = ubi32_serdes_default_baud_rate;
	int parity = 'n', bits = 8, flow = 'n';

	if (options)
		uart_parse_options(options, &baud, &parity, &bits, &flow);
	ubi32_serdes_hw_init(&ubi32_serdes_port, baud);

	return uart_set_options(&ubi32_serdes_port, co, baud, parity, bits, flow);
}

static struct console ubi32_serdes_console = {
	.name		= UBI32_SERDES_NAME,
	.write		= ubi32_serdes_console_write,
	.device		= uart_console_device,
	.setup		= ubi32_serdes_console_setup,
	.flags		= CON_PRINTBUFFER,
	.index		= -1,
	.data		= &ubi32_serdes_reg,
};

static int __init ubi32_serdes_console_init(void)
{
	register_console(&ubi32_serdes_console);
	return 0;
}
console_initcall(ubi32_serdes_console_init);

#define UBI32_SERDES_CONSOLE	(&ubi32_serdes_console)
#else
#define UBI32_SERDES_CONSOLE	NULL
#endif

static struct uart_driver ubi32_serdes_reg = {
	.owner		= THIS_MODULE,
	.driver_name	= "ubi32_serdes",
	.dev_name	= UBI32_SERDES_NAME,
	.major		= UBI32_SERDES_MAJOR,
	.minor		= UBI32_SERDES_MINOR,
	.nr		= 1,
	.cons		= UBI32_SERDES_CONSOLE,
};

static int ubi32_serdes_probe(struct platform_device *pdev)
{
	struct uart_port *port = &ubi32_serdes_port;
	struct resource *mem, *irq;

	mem = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (mem && mem->start != port->mapbase) {
		/* The console is on another port. */
		if (uart_console(port))
			return -EBUSY;
		port->membase = (void __iomem *)mem->start;
		port->mapbase = mem->start;
	}

	irq = platform_get_resource(pdev, IORESOURCE_IRQ, 0);
	if (irq && irq->start != port->irq) {
		dev_info(&pdev->dev, "using irq %d instead of %d\n",
			 (int)irq->start, port->irq);
		port->irq = irq->start;
	}

	port->dev = &pdev->dev;
	if (!uart_console(port))
		ubi32_serdes_hw_init(port, ubi32_serdes_default_baud_rate);

	return uart_add_one_port(&ubi32_serdes_reg, port);
}

static void ubi32_serdes_remove(struct platform_device *pdev)
{
	uart_remove_one_port(&ubi32_serdes_reg, &ubi32_serdes_port);
}

static struct platform_driver ubi32_serdes_driver = {
	.probe	= ubi32_serdes_probe,
	.remove	= ubi32_serdes_remove,
	.driver	= {
		.name = DRIVER_NAME,
	},
};

static int __init ubi32_serdes_init(void)
{
	int ret;

	pr_info("Serial: Ubicom32 serdes uart serial driver\n");

	ret = uart_register_driver(&ubi32_serdes_reg);
	if (ret)
		return ret;

	ret = platform_driver_register(&ubi32_serdes_driver);
	if (ret)
		uart_unregister_driver(&ubi32_serdes_reg);
	return ret;
}
device_initcall(ubi32_serdes_init);

MODULE_AUTHOR("Rainer Keller <rkeller@ubicom.com>, Patrick Tjin <pattjin@ubicom.com>");
MODULE_DESCRIPTION("Ubicom SERDES serial port driver");
MODULE_LICENSE("GPL");
MODULE_ALIAS_CHARDEV_MAJOR(UBI32_SERDES_MAJOR);
MODULE_ALIAS("platform:" DRIVER_NAME);
