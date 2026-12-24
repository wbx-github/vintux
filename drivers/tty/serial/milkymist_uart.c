// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Milkymist UART driver
 *
 * Copyright (C) 2011 Michael Walle <michael@walle.cc>
 * Copyright (C) 2009 Sebastien Bourdeauducq, Takeshi Matsuya
 * Copyright (C) 2006 Peter Korsgaard <jacmet@sunsite.dk>
 * Copyright (C) 2007 Secret Lab Technologies Ltd.
 *
 * based on uartlite.c
 */

#include <linux/console.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/serial.h>
#include <linux/serial_core.h>
#include <linux/tty.h>
#include <linux/tty_flip.h>

#define MILKYMIST_UART_MINOR	64
#define MILKYMIST_NR_UARTS	CONFIG_SERIAL_MILKYMIST_NR_UARTS

#define UART_RXTX		0x00
#define UART_DIV		0x04
#define UART_STAT		0x08
#define UART_CTRL		0x0c

#define UART_STAT_THRE		BIT(0)
#define UART_STAT_RX_EVT	BIT(1)
#define UART_STAT_TX_EVT	BIT(2)

#define UART_CTRL_RX_INT	BIT(0)
#define UART_CTRL_TX_INT	BIT(1)

static struct uart_port milkymist_uart_ports[MILKYMIST_NR_UARTS];

static u32 milkymist_uart_read(struct uart_port *port, unsigned int reg)
{
	return ioread32be(port->membase + reg);
}

static void milkymist_uart_write(struct uart_port *port, unsigned int reg,
				 u32 val)
{
	iowrite32be(val, port->membase + reg);
}

/*
 * There is no FIFO: send one character, the next one follows from the
 * interrupt when it is out.
 */
static void milkymist_uart_tx_char(struct uart_port *port)
{
	u8 ch;

	uart_port_tx_limited(port, ch, 1,
			     milkymist_uart_read(port, UART_STAT) & UART_STAT_THRE,
			     milkymist_uart_write(port, UART_RXTX, ch),
			     ({}));
}

static void milkymist_uart_rx_char(struct uart_port *port)
{
	u8 ch = milkymist_uart_read(port, UART_RXTX);

	port->icount.rx++;
	if (!uart_prepare_sysrq_char(port, ch))
		uart_insert_char(port, 0, 0, ch, TTY_NORMAL);
}

static irqreturn_t milkymist_uart_isr(int irq, void *data)
{
	struct uart_port *port = data;
	u32 stat;

	uart_port_lock(port);

	stat = milkymist_uart_read(port, UART_STAT) &
	       (UART_STAT_RX_EVT | UART_STAT_TX_EVT);

	/* the receiver may overwrite the character once RX_EVT is cleared */
	if (stat & UART_STAT_RX_EVT)
		milkymist_uart_rx_char(port);
	milkymist_uart_write(port, UART_STAT, stat);
	if (stat & UART_STAT_TX_EVT)
		milkymist_uart_tx_char(port);

	uart_unlock_and_check_sysrq(port);

	if (stat & UART_STAT_RX_EVT)
		tty_flip_buffer_push(&port->state->port);

	return IRQ_RETVAL(stat);
}

static void milkymist_uart_start_tx(struct uart_port *port)
{
	/* does nothing while a character is still being sent */
	milkymist_uart_tx_char(port);
}

static unsigned int milkymist_uart_tx_empty(struct uart_port *port)
{
	return milkymist_uart_read(port, UART_STAT) & UART_STAT_THRE ?
	       TIOCSER_TEMT : 0;
}

static void milkymist_uart_set_mctrl(struct uart_port *port, unsigned int mctrl)
{
}

static unsigned int milkymist_uart_get_mctrl(struct uart_port *port)
{
	return TIOCM_CTS | TIOCM_DSR | TIOCM_CAR;
}

static void milkymist_uart_stop_tx(struct uart_port *port)
{
}

static void milkymist_uart_stop_rx(struct uart_port *port)
{
	milkymist_uart_write(port, UART_CTRL,
			     milkymist_uart_read(port, UART_CTRL) &
			     ~UART_CTRL_RX_INT);
}

static int milkymist_uart_startup(struct uart_port *port)
{
	int ret;

	ret = request_irq(port->irq, milkymist_uart_isr, 0, "milkymist_uart",
			  port);
	if (ret)
		return ret;

	/* ack events */
	milkymist_uart_write(port, UART_STAT,
			     UART_STAT_TX_EVT | UART_STAT_RX_EVT);
	milkymist_uart_write(port, UART_CTRL,
			     UART_CTRL_RX_INT | UART_CTRL_TX_INT);
	return 0;
}

static void milkymist_uart_shutdown(struct uart_port *port)
{
	milkymist_uart_write(port, UART_CTRL, 0);
	free_irq(port->irq, port);
}

static void milkymist_uart_set_termios(struct uart_port *port,
				       struct ktermios *termios,
				       const struct ktermios *old)
{
	unsigned int baud, quot;
	unsigned long flags;

	/* 8N1 only */
	termios->c_cflag &= ~(CSIZE | CSTOPB | PARENB | CRTSCTS | CMSPAR);
	termios->c_cflag |= CS8;

	baud = uart_get_baud_rate(port, termios, old, 0, port->uartclk / 16);
	quot = uart_get_divisor(port, baud);

	uart_port_lock_irqsave(port, &flags);
	uart_update_timeout(port, termios->c_cflag, baud);
	milkymist_uart_write(port, UART_DIV, quot);
	uart_port_unlock_irqrestore(port, flags);
}

static const char *milkymist_uart_type(struct uart_port *port)
{
	return "Milkymist UART";
}

static void milkymist_uart_config_port(struct uart_port *port, int flags)
{
	port->type = PORT_GENERIC;
}

static int milkymist_uart_verify_port(struct uart_port *port,
				      struct serial_struct *ser)
{
	if (ser->type != PORT_UNKNOWN && ser->type != PORT_GENERIC)
		return -EINVAL;
	return 0;
}

static const struct uart_ops milkymist_uart_ops = {
	.tx_empty	= milkymist_uart_tx_empty,
	.set_mctrl	= milkymist_uart_set_mctrl,
	.get_mctrl	= milkymist_uart_get_mctrl,
	.stop_tx	= milkymist_uart_stop_tx,
	.start_tx	= milkymist_uart_start_tx,
	.stop_rx	= milkymist_uart_stop_rx,
	.startup	= milkymist_uart_startup,
	.shutdown	= milkymist_uart_shutdown,
	.set_termios	= milkymist_uart_set_termios,
	.type		= milkymist_uart_type,
	.config_port	= milkymist_uart_config_port,
	.verify_port	= milkymist_uart_verify_port,
};

static struct uart_driver milkymist_uart_driver;

#ifdef CONFIG_SERIAL_MILKYMIST_CONSOLE
static void milkymist_uart_wait_tx(struct uart_port *port)
{
	int i;

	for (i = 0; i < 100000; i++) {
		if (milkymist_uart_read(port, UART_STAT) & UART_STAT_THRE)
			break;
		cpu_relax();
	}
}

static void milkymist_uart_console_putchar(struct uart_port *port,
					   unsigned char ch)
{
	milkymist_uart_wait_tx(port);
	milkymist_uart_write(port, UART_RXTX, ch);
}

static void milkymist_uart_console_write(struct console *co, const char *s,
					 unsigned int count)
{
	struct uart_port *port = &milkymist_uart_ports[co->index];
	unsigned long flags;
	int locked = 1;

	if (oops_in_progress)
		locked = uart_port_trylock_irqsave(port, &flags);
	else
		uart_port_lock_irqsave(port, &flags);

	uart_console_write(port, s, count, milkymist_uart_console_putchar);
	milkymist_uart_wait_tx(port);

	/*
	 * TX_EVT is left pending: a character from the tty may have been on
	 * its way, whose interrupt has to send the next one.
	 */

	if (locked)
		uart_port_unlock_irqrestore(port, flags);
}

static int milkymist_uart_console_setup(struct console *co, char *options)
{
	struct uart_port *port;
	int baud = 115200;
	int bits = 8;
	int parity = 'n';
	int flow = 'n';

	if (co->index < 0 || co->index >= MILKYMIST_NR_UARTS)
		return -EINVAL;

	port = &milkymist_uart_ports[co->index];
	if (!port->membase)
		return -ENODEV;

	if (options)
		uart_parse_options(options, &baud, &parity, &bits, &flow);

	return uart_set_options(port, co, baud, parity, bits, flow);
}

static struct console milkymist_uart_console = {
	.name	= "ttyS",
	.write	= milkymist_uart_console_write,
	.device	= uart_console_device,
	.setup	= milkymist_uart_console_setup,
	.flags	= CON_PRINTBUFFER,
	.index	= -1,
	.data	= &milkymist_uart_driver,
};
#define MILKYMIST_UART_CONSOLE	(&milkymist_uart_console)

static void milkymist_uart_early_write(struct console *co, const char *s,
				       unsigned int count)
{
	struct earlycon_device *dev = co->data;

	uart_console_write(&dev->port, s, count,
			   milkymist_uart_console_putchar);
}

static int __init milkymist_uart_early_setup(struct earlycon_device *dev,
					     const char *options)
{
	if (!dev->port.membase)
		return -ENODEV;

	/* the boot loader has set the baud rate */
	dev->con->write = milkymist_uart_early_write;
	return 0;
}
OF_EARLYCON_DECLARE(milkymist, "milkymist,uart", milkymist_uart_early_setup);
#else
#define MILKYMIST_UART_CONSOLE	NULL
#endif

static struct uart_driver milkymist_uart_driver = {
	.owner		= THIS_MODULE,
	.driver_name	= "milkymist_uart",
	.dev_name	= "ttyS",
	.major		= TTY_MAJOR,
	.minor		= MILKYMIST_UART_MINOR,
	.nr		= MILKYMIST_NR_UARTS,
	.cons		= MILKYMIST_UART_CONSOLE,
};

static int milkymist_uart_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct uart_port *port;
	struct resource *res;
	void __iomem *base;
	int id, irq, ret;
	u32 clk;

	id = of_alias_get_id(dev->of_node, "serial");
	if (id < 0)
		id = 0;
	if (id >= MILKYMIST_NR_UARTS)
		return dev_err_probe(dev, -EINVAL, "serial%d too large\n", id);

	port = &milkymist_uart_ports[id];
	if (port->membase)
		return dev_err_probe(dev, -EBUSY, "serial%d in use\n", id);

	if (of_property_read_u32(dev->of_node, "clock-frequency", &clk))
		return dev_err_probe(dev, -EINVAL, "no clock-frequency\n");

	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		return irq;

	base = devm_platform_get_and_ioremap_resource(pdev, 0, &res);
	if (IS_ERR(base))
		return PTR_ERR(base);

	port->line = id;
	port->regshift = 2;
	port->iotype = UPIO_MEM32BE;
	port->mapbase = res->start;
	port->membase = base;
	port->flags = UPF_BOOT_AUTOCONF;
	port->irq = irq;
	port->fifosize = 1;
	port->ops = &milkymist_uart_ops;
	port->uartclk = clk;
	port->dev = dev;
	port->has_sysrq = IS_ENABLED(CONFIG_SERIAL_MILKYMIST_CONSOLE);
	spin_lock_init(&port->lock);

	platform_set_drvdata(pdev, port);

	ret = uart_add_one_port(&milkymist_uart_driver, port);
	if (ret)
		port->membase = NULL;
	return ret;
}

static void milkymist_uart_remove(struct platform_device *pdev)
{
	struct uart_port *port = platform_get_drvdata(pdev);

	uart_remove_one_port(&milkymist_uart_driver, port);
	port->membase = NULL;
}

static const struct of_device_id milkymist_uart_match[] = {
	{ .compatible = "milkymist,uart", },
	{},
};
MODULE_DEVICE_TABLE(of, milkymist_uart_match);

static struct platform_driver milkymist_uart_platform_driver = {
	.driver = {
		.name = "milkymist_uart",
		.of_match_table = milkymist_uart_match,
	},
	.probe	= milkymist_uart_probe,
	.remove	= milkymist_uart_remove,
};

static int __init milkymist_uart_init(void)
{
	int ret;

	ret = uart_register_driver(&milkymist_uart_driver);
	if (ret)
		return ret;

	ret = platform_driver_register(&milkymist_uart_platform_driver);
	if (ret)
		uart_unregister_driver(&milkymist_uart_driver);
	return ret;
}
module_init(milkymist_uart_init);

static void __exit milkymist_uart_exit(void)
{
	platform_driver_unregister(&milkymist_uart_platform_driver);
	uart_unregister_driver(&milkymist_uart_driver);
}
module_exit(milkymist_uart_exit);

MODULE_AUTHOR("Milkymist Project");
MODULE_DESCRIPTION("Milkymist UART driver");
MODULE_LICENSE("GPL");
