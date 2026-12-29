// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2002  David McCullough <davidm@snapgear.com>
 * Copyright (C) 2003  Paul Mundt <lethal@linux-sh.org>
 *
 * Based on files with the following comments:
 *
 *           Copyright (C) 2000  Kazumoto Kojima
 *
 *           Modified for 7751 Solution Engine by
 *           Ian da Silva and Jeremy Siegel, 2001.
 */
#include <linux/init.h>
#include <linux/irq.h>
#include <linux/interrupt.h>
#include <linux/timer.h>
#include <linux/delay.h>
#include <linux/sched.h>
#include <linux/etherdevice.h>
#include <linux/mtd/partitions.h>
#include <linux/mtd/physmap.h>
#include <linux/netdevice.h>
#include <linux/pci.h>
#include <linux/platform_device.h>
#include <asm/machvec.h>
#include <mach/secureedge5410.h>
#include <asm/irq.h>
#include <asm/io.h>
#include <cpu/timer.h>

unsigned short secureedge5410_ioport;

/*
 * External hardware watchdog. It can not be disabled and is serviced by
 * reading from this address, the bootloader does the same from its
 * timer loop.
 */
#define SECUREEDGE_WDT_ADDR	0xb8000000
#define SECUREEDGE_WDT_PERIOD	(HZ / 10)

static void secureedge5410_wdt_service(void)
{
	(void)__raw_readb(SECUREEDGE_WDT_ADDR);
}

static void secureedge5410_wdt_timer_fn(struct timer_list *t);
static DEFINE_TIMER(secureedge5410_wdt_timer, secureedge5410_wdt_timer_fn);

static void secureedge5410_wdt_timer_fn(struct timer_list *t)
{
	secureedge5410_wdt_service();
	mod_timer(&secureedge5410_wdt_timer, jiffies + SECUREEDGE_WDT_PERIOD);
}

static int __init secureedge5410_wdt_init(void)
{
	secureedge5410_wdt_timer_fn(&secureedge5410_wdt_timer);
	pr_info("SnapGear: servicing hardware watchdog\n");
	return 0;
}
early_initcall(secureedge5410_wdt_init);

/* The timer is not running yet, printing the boot log takes some time */
static int __init secureedge5410_wdt_console_init(void)
{
	secureedge5410_wdt_service();
	return 0;
}
console_initcall(secureedge5410_wdt_console_init);

static void __init secureedge5410_setup(char **cmdline_p)
{
	secureedge5410_wdt_service();
}

/*
 * 16 MB NOR flash. Only the image is writeable. The other partitions are
 * read-only on purpose, a damaged boot partition can only be repaired
 * with external hardware.
 */
static struct mtd_partition secureedge5410_partitions[] = {
	{
		.name		= "Boot data",
		.offset		= 0x00000000,
		.size		= 0x00020000,
		.mask_flags	= MTD_WRITEABLE,
	}, {
		.name		= "Config",
		.offset		= 0x00020000,
		.size		= 0x00100000,
		.mask_flags	= MTD_WRITEABLE,
	}, {
		.name		= "Image",
		.offset		= 0x00120000,
		.size		= 0x00ee0000,
	}, {
		.name		= "Flash",
		.offset		= 0x00000000,
		.size		= 0x01000000,
		.mask_flags	= MTD_WRITEABLE,
	},
};

static struct physmap_flash_data secureedge5410_flash_data = {
	.width		= 1,
	.parts		= secureedge5410_partitions,
	.nr_parts	= ARRAY_SIZE(secureedge5410_partitions),
};

static struct resource secureedge5410_flash_resource =
	DEFINE_RES_MEM(0x00000000, 0x01000000);

static struct platform_device secureedge5410_flash_device = {
	.name		= "physmap-flash",
	.id		= -1,
	.resource	= &secureedge5410_flash_resource,
	.num_resources	= 1,
	.dev		= {
		.platform_data	= &secureedge5410_flash_data,
	},
};

/*
 * The EEPROMs of the network chips only contain a dummy MAC address, the
 * real ones are stored in the boot flash: 4 * 6 bytes, 6 bytes padding
 * and a magic. The network ports are PCI slot 13 to 15.
 */
#define SECUREEDGE_MAC_ADDR	0xa000c000
#define SECUREEDGE_MAC_MAGIC	30
#define SECUREEDGE_MAC_SLOT	13
#define SECUREEDGE_MAC_NUM	3

static u8 secureedge5410_macs[SECUREEDGE_MAC_NUM][ETH_ALEN];

static int secureedge5410_netdev_event(struct notifier_block *nb,
				       unsigned long event, void *ptr)
{
	struct net_device *dev = netdev_notifier_info_to_dev(ptr);
	unsigned int port;

	if (event != NETDEV_POST_INIT || !dev->dev.parent ||
	    !dev_is_pci(dev->dev.parent))
		return NOTIFY_DONE;

	port = PCI_SLOT(to_pci_dev(dev->dev.parent)->devfn) - SECUREEDGE_MAC_SLOT;
	if (port < SECUREEDGE_MAC_NUM &&
	    is_valid_ether_addr(secureedge5410_macs[port]))
		eth_hw_addr_set(dev, secureedge5410_macs[port]);

	return NOTIFY_DONE;
}

static struct notifier_block secureedge5410_netdev_nb = {
	.notifier_call	= secureedge5410_netdev_event,
};

static int __init secureedge5410_devices_setup(void)
{
	unsigned long p = SECUREEDGE_MAC_ADDR;
	int i;

	/* must be read before the flash driver starts to use the chip */
	if (__raw_readb(p + SECUREEDGE_MAC_MAGIC) == 0xab &&
	    __raw_readb(p + SECUREEDGE_MAC_MAGIC + 1) == 0xba) {
		for (i = 0; i < sizeof(secureedge5410_macs); i++)
			((u8 *)secureedge5410_macs)[i] = __raw_readb(p + i);
		if (IS_ENABLED(CONFIG_NET))
			register_netdevice_notifier(&secureedge5410_netdev_nb);
	} else {
		pr_warn("SnapGear: no MAC addresses found in flash\n");
	}

	return platform_device_register(&secureedge5410_flash_device);
}
/* after net_dev_init(), before the network and flash drivers */
fs_initcall(secureedge5410_devices_setup);

/*
 * EraseConfig handling functions
 */
static irqreturn_t eraseconfig_interrupt(int irq, void *dev_id)
{
	printk("SnapGear: erase switch interrupt!\n");

	return IRQ_HANDLED;
}

static int __init eraseconfig_init(void)
{
	unsigned int irq = evt2irq(0x240);

	printk("SnapGear: EraseConfig init\n");

	/* Setup "EraseConfig" switch on external IRQ 0 */
	if (request_irq(irq, eraseconfig_interrupt, 0, "Erase Config", NULL))
		printk("SnapGear: failed to register IRQ%d for Reset witch\n",
				irq);
	else
		printk("SnapGear: registered EraseConfig switch on IRQ%d\n",
				irq);
	return 0;
}
device_initcall(eraseconfig_init);

/*
 * Initialize IRQ setting
 *
 * IRL0 = erase switch
 * IRL1 = eth0
 * IRL2 = eth1
 * IRL3 = crypto
 */
static void __init init_snapgear_IRQ(void)
{
	printk("Setup SnapGear IRQ/IPR ...\n");
	/* enable individual interrupt mode for externals */
	plat_irq_setup_pins(IRQ_MODE_IRQ);
	secureedge5410_wdt_service();
}

/*
 * The Machine Vector
 */
static struct sh_machine_vector mv_snapgear __initmv = {
	.mv_name		= "SnapGear SecureEdge5410",
	.mv_setup		= secureedge5410_setup,
	.mv_init_irq		= init_snapgear_IRQ,
};
