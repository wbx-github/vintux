// SPDX-License-Identifier: GPL-2.0
/*
 * Console I/O for the GDB V850E simulator
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#include <linux/console.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/poll.h>
#include <linux/timer.h>
#include <linux/tty.h>
#include <linux/tty_driver.h>
#include <linux/tty_flip.h>

#include <asm/simsyscall.h>

static struct tty_driver *simcons_driver;
static struct tty_port simcons_port;

static void simcons_poll(struct timer_list *unused);
static DEFINE_TIMER(simcons_timer, simcons_poll);

/* There is no interrupt for the input, look for it with each tick. */
static void simcons_poll(struct timer_list *unused)
{
	struct pollfd pfd = {
		.fd	= 0,
		.events	= POLLIN,
	};
	char buf[32];
	long len;

	if (V850_SIM_SYSCALL(poll, &pfd, 1, 0) > 0 && (pfd.revents & POLLIN)) {
		len = V850_SIM_SYSCALL(read, 0, buf, sizeof(buf));
		if (len > 0) {
			tty_insert_flip_string(&simcons_port, buf, len);
			tty_flip_buffer_push(&simcons_port);
		}
	}
	mod_timer(&simcons_timer, jiffies + 1);
}

static int simcons_port_activate(struct tty_port *port, struct tty_struct *tty)
{
	mod_timer(&simcons_timer, jiffies + 1);
	return 0;
}

static void simcons_port_shutdown(struct tty_port *port)
{
	timer_delete_sync(&simcons_timer);
}

static const struct tty_port_operations simcons_port_ops = {
	.activate	= simcons_port_activate,
	.shutdown	= simcons_port_shutdown,
};

static int simcons_tty_open(struct tty_struct *tty, struct file *filp)
{
	return tty_port_open(&simcons_port, tty, filp);
}

static void simcons_tty_close(struct tty_struct *tty, struct file *filp)
{
	tty_port_close(&simcons_port, tty, filp);
}

static void simcons_tty_hangup(struct tty_struct *tty)
{
	tty_port_hangup(&simcons_port);
}

static ssize_t simcons_tty_write(struct tty_struct *tty, const u8 *buf,
				 size_t count)
{
	return V850_SIM_SYSCALL(write, 1, buf, count);
}

static unsigned int simcons_tty_write_room(struct tty_struct *tty)
{
	/* Completely arbitrary. */
	return 0x10000;
}

static const struct tty_operations simcons_ops = {
	.open		= simcons_tty_open,
	.close		= simcons_tty_close,
	.hangup		= simcons_tty_hangup,
	.write		= simcons_tty_write,
	.write_room	= simcons_tty_write_room,
};

static int __init simcons_tty_init(void)
{
	struct tty_driver *driver;
	int err;

	driver = tty_alloc_driver(1, TTY_DRIVER_RESET_TERMIOS |
				  TTY_DRIVER_REAL_RAW);
	if (IS_ERR(driver))
		return PTR_ERR(driver);

	driver->driver_name = "simcons";
	driver->name = "simcons";
	driver->major = TTY_MAJOR;
	driver->minor_start = 64;
	driver->type = TTY_DRIVER_TYPE_SYSCONS;
	driver->init_termios = tty_std_termios;
	tty_set_operations(driver, &simcons_ops);

	tty_port_init(&simcons_port);
	simcons_port.ops = &simcons_port_ops;
	tty_port_link_device(&simcons_port, driver, 0);

	err = tty_register_driver(driver);
	if (err) {
		tty_driver_kref_put(driver);
		tty_port_destroy(&simcons_port);
		return err;
	}
	simcons_driver = driver;
	return 0;
}
device_initcall(simcons_tty_init);

static void simcons_write(struct console *co, const char *buf, unsigned int len)
{
	V850_SIM_SYSCALL(write, 1, buf, len);
}

static struct tty_driver *simcons_device(struct console *c, int *index)
{
	*index = c->index;
	return simcons_driver;
}

static struct console simcons = {
	.name	= "simcons",
	.write	= simcons_write,
	.device	= simcons_device,
	.flags	= CON_PRINTBUFFER,
	.index	= -1,
};

static int __init simcons_console_init(void)
{
	V850_SIM_SYSCALL(make_raw, 0, 0, 0);
	register_console(&simcons);
	return 0;
}
console_initcall(simcons_console_init);
