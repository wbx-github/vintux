// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Board support for the Arcturus Networks uCBF54x-EMM module
 *
 * The description of the hardware is based on the board code of the
 * Arcturus Networks uClinux distribution (Linux 2.6.28.10):
 *   Copyright 2009-2013 Arcturus Networks Inc.
 *   Copyright 2005 National ICT Australia (NICTA)
 *   Copyright 2004-2008 Analog Devices Inc.
 */

#include <linux/ctype.h>
#include <linux/etherdevice.h>
#include <linux/gpio.h>
#include <linux/gpio_keys.h>
#include <linux/i2c.h>
#include <linux/input.h>
#include <linux/irq.h>
#include <linux/jiffies.h>
#include <linux/leds.h>
#include <linux/mtd/mtd.h>
#include <linux/mtd/partitions.h>
#include <linux/mtd/physmap.h>
#include <linux/pinctrl/machine.h>
#include <linux/platform_data/pinctrl-adi2.h>
#include <linux/platform_device.h>
#include <linux/smsc911x.h>
#include <linux/timer.h>
#include <asm/bfin_serial.h>
#include <asm/dma.h>
#include <asm/dpmc.h>
#include <asm/early_platform.h>
#include <asm/gpio.h>
#include <asm/portmux.h>

/*
 * Name the Board for the /proc/cpuinfo
 */
const char bfin_board_name[] = "Arcturus uCBF54x-EMM";

#define FLASH_BASE	0x20000000
#define FLASH_SIZE	0x02000000
#define FLASH_ENV_OFS	0x00020000
#define FLASH_ENV_SIZE	0x00020000

/*
 * Pin controller, pin interrupts and GPIO ports
 */

static struct platform_device bfin_pinctrl_device = {
	.name = "pinctrl-adi2",
	.id = 0,
};

#define BFIN_PINT(n)							\
static struct resource bfin_pint##n##_resources[] = {			\
	DEFINE_RES_MEM(PINT##n##_MASK_SET,				\
		       PINT##n##_LATCH + 4 - PINT##n##_MASK_SET),	\
	DEFINE_RES_IRQ(IRQ_PINT##n),					\
};									\
static struct platform_device bfin_pint##n##_device = {			\
	.name = "adi-gpio-pint",					\
	.id = n,							\
	.num_resources = ARRAY_SIZE(bfin_pint##n##_resources),		\
	.resource = bfin_pint##n##_resources,				\
}

BFIN_PINT(0);
BFIN_PINT(1);
BFIN_PINT(2);
BFIN_PINT(3);

#define NO_PINT		255

#define BFIN_GPIO_PORT(P, p, nr, width, pint, upper, map)		\
static struct resource bfin_gp##p##_resources[] = {			\
	DEFINE_RES_MEM(PORT##P##_FER,					\
		       PORT##P##_MUX + 4 - PORT##P##_FER),		\
	DEFINE_RES_IRQ(IRQ_P##P##0),					\
};									\
static struct adi_pinctrl_gpio_platform_data bfin_gp##p##_pdata = {	\
	.port_gpio_base	= GPIO_P##P##0,					\
	.port_pin_base	= GPIO_P##P##0,					\
	.port_width	= width,					\
	.pint_id	= pint,						\
	.pint_assign	= upper,					\
	.pint_map	= map,						\
};									\
static struct platform_device bfin_gp##p##_device = {			\
	.name = "adi-gpio",						\
	.id = nr,							\
	.num_resources = ARRAY_SIZE(bfin_gp##p##_resources),		\
	.resource = bfin_gp##p##_resources,				\
	.dev.platform_data = &bfin_gp##p##_pdata,			\
}

/*
 * PINT0 and PINT1 serve the ports A and B, PINT2 and PINT3 the ports C to J.
 * The Ethernet interrupt is connected to PJ11, so port J gets the upper half
 * of PINT2 instead of port C.
 */
BFIN_GPIO_PORT(A, a, 0, GPIO_BANKSIZE, 0, true, 0);
BFIN_GPIO_PORT(B, b, 1, 15, 1, true, 1);
BFIN_GPIO_PORT(C, c, 2, 14, NO_PINT, false, 0);
BFIN_GPIO_PORT(D, d, 3, GPIO_BANKSIZE, 2, false, 1);
BFIN_GPIO_PORT(E, e, 4, GPIO_BANKSIZE, 3, true, 2);
BFIN_GPIO_PORT(F, f, 5, GPIO_BANKSIZE, 3, false, 3);
BFIN_GPIO_PORT(G, g, 6, GPIO_BANKSIZE, NO_PINT, false, 0);
BFIN_GPIO_PORT(H, h, 7, 14, NO_PINT, false, 0);
BFIN_GPIO_PORT(I, i, 8, GPIO_BANKSIZE, NO_PINT, false, 0);
BFIN_GPIO_PORT(J, j, 9, 14, 2, true, 7);

/* Pin control settings */
static const struct pinctrl_map bfin_pinmux_map[] __initconst = {
	PIN_MAP_MUX_GROUP_DEFAULT("bfin-uart.0", "pinctrl-adi2.0", NULL, "uart0"),
	PIN_MAP_MUX_GROUP_DEFAULT("bfin-uart.1", "pinctrl-adi2.0", NULL, "uart1"),
	PIN_MAP_MUX_GROUP_DEFAULT("i2c-bfin-twi.0", "pinctrl-adi2.0", NULL, "twi0"),
	PIN_MAP_MUX_GROUP_DEFAULT("i2c-bfin-twi.1", "pinctrl-adi2.0", NULL, "twi1"),
	/* the address lines A4 to A25 */
	PIN_MAP_MUX_GROUP_DEFAULT("physmap-flash.0", "pinctrl-adi2.0", NULL, "smc0"),
};

#if IS_ENABLED(CONFIG_RTC_DRV_BFIN)
static struct platform_device rtc_device = {
	.name = "rtc-bfin",
	.id   = -1,
};
#endif

#if IS_ENABLED(CONFIG_SERIAL_BFIN)
#ifdef CONFIG_EARLY_PRINTK
#define BFIN_UART_FER(P)						\
	{								\
		.start = PORT##P##_FER,					\
		.end = PORT##P##_FER + 2,				\
		.flags = IORESOURCE_REG,				\
	},
#else
#define BFIN_UART_FER(P)
#endif

#define BFIN_UART(n, P)							\
static struct resource bfin_uart##n##_resources[] = {			\
	{								\
		.start = UART##n##_DLL,					\
		.end = UART##n##_RBR + 2,				\
		.flags = IORESOURCE_MEM,				\
	},								\
	BFIN_UART_FER(P)						\
	DEFINE_RES_IRQ(IRQ_UART##n##_TX),				\
	DEFINE_RES_IRQ(IRQ_UART##n##_RX),				\
	DEFINE_RES_IRQ(IRQ_UART##n##_ERROR),				\
	DEFINE_RES_DMA(CH_UART##n##_TX),				\
	DEFINE_RES_DMA(CH_UART##n##_RX),				\
};									\
static unsigned short bfin_uart##n##_peripherals[] = {			\
	P_UART##n##_TX, P_UART##n##_RX, 0				\
};									\
static struct platform_device bfin_uart##n##_device = {			\
	.name = "bfin-uart",						\
	.id = n,							\
	.num_resources = ARRAY_SIZE(bfin_uart##n##_resources),		\
	.resource = bfin_uart##n##_resources,				\
	.dev.platform_data = &bfin_uart##n##_peripherals,		\
}

#ifdef CONFIG_SERIAL_BFIN_UART0
BFIN_UART(0, E);
#endif
#ifdef CONFIG_SERIAL_BFIN_UART1
BFIN_UART(1, H);
#endif
#endif

#if IS_ENABLED(CONFIG_SMSC911X)
static struct resource smsc911x_resources[] = {
	DEFINE_RES_MEM_NAMED(0x24000000, 0x100, "smsc911x-memory"),
	{
		.start = IRQ_PJ11,
		.end = IRQ_PJ11,
		.flags = IORESOURCE_IRQ | IORESOURCE_IRQ_LOWLEVEL,
	},
};

static struct smsc911x_platform_config smsc911x_config = {
	.flags = SMSC911X_USE_32BIT,
	.irq_polarity = SMSC911X_IRQ_POLARITY_ACTIVE_LOW,
	.irq_type = SMSC911X_IRQ_TYPE_OPEN_DRAIN,
	.phy_interface = PHY_INTERFACE_MODE_MII,
};

static struct platform_device smsc911x_device = {
	.name = "smsc911x",
	.id = 0,
	.num_resources = ARRAY_SIZE(smsc911x_resources),
	.resource = smsc911x_resources,
	.dev.platform_data = &smsc911x_config,
};
#endif

#if IS_ENABLED(CONFIG_MTD_PHYSMAP)
/*
 * The default layout of uCbootloader, used if there is no partition table in
 * its environment. The numbered partitions have to come first, because the
 * boot loader passes command lines like root=/dev/mtdblock1 for partition 1.
 */
#define FIXED_PARTS	2
#define MAX_PARTS	10

static char ucbf54x_part_names[MAX_PARTS][2];

static const struct mtd_partition ucbf54x_fixed_partitions[FIXED_PARTS] = {
	{
		.name       = "ENV",
		.size       = FLASH_ENV_SIZE,
		.offset     = FLASH_ENV_OFS,
		.mask_flags = MTD_WRITEABLE,
	}, {
		.name       = "BOOT",
		.size       = FLASH_ENV_OFS,
		.offset     = 0,
		.mask_flags = MTD_WRITEABLE,
	},
};

static struct mtd_partition ucbf54x_partitions[MAX_PARTS + FIXED_PARTS] = {
	{
		.name       = "0",
		.size       = 0x200000,
		.offset     = 0x40000,
	}, {
		.name       = "1",
		.size       = 0x8c0000,
		.offset     = 0x240000,
	}, {
		.name       = "2",
		.size       = 0x600000,
		.offset     = 0xb00000,
	}, {
		.name       = "3",
		.size       = 0xf00000,
		.offset     = 0x1100000,
	},
};

/* "mtdparts=" on the command line overrides the partition table */
static const char * const ucbf54x_part_probes[] = { "cmdlinepart", NULL };

static struct physmap_flash_data ucbf54x_flash_data = {
	.width      = 2,
	.parts      = ucbf54x_partitions,
	.part_probe_types = ucbf54x_part_probes,
};

static struct resource ucbf54x_flash_resource =
	DEFINE_RES_MEM(FLASH_BASE, FLASH_SIZE);

static struct platform_device ucbf54x_flash_device = {
	.name = "physmap-flash",
	.id = 0,
	.num_resources = 1,
	.resource = &ucbf54x_flash_resource,
	.dev.platform_data = &ucbf54x_flash_data,
};
#endif

#if IS_ENABLED(CONFIG_I2C_BLACKFIN_TWI)
#define BFIN_TWI(n)							\
static const u16 bfin_twi##n##_pins[] = {				\
	P_TWI##n##_SCL, P_TWI##n##_SDA, 0				\
};									\
static struct resource bfin_twi##n##_resources[] = {			\
	DEFINE_RES_MEM(TWI##n##_REGBASE, 0x100),			\
	DEFINE_RES_IRQ(IRQ_TWI##n),					\
};									\
static struct platform_device i2c_bfin_twi##n##_device = {		\
	.name = "i2c-bfin-twi",						\
	.id = n,							\
	.num_resources = ARRAY_SIZE(bfin_twi##n##_resources),		\
	.resource = bfin_twi##n##_resources,				\
	.dev.platform_data = (void *)&bfin_twi##n##_pins,		\
}

BFIN_TWI(0);
BFIN_TWI(1);
#endif

/* The buttons and LEDs are on the uCevolution carrier board */
#if IS_ENABLED(CONFIG_KEYBOARD_GPIO)
static struct gpio_keys_button ucbf54x_buttons[] = {
	{ .code = BTN_0, .gpio = GPIO_PD8, .active_low = 1, .desc = "SW1", .debounce_interval = 10 },
	{ .code = BTN_1, .gpio = GPIO_PD9, .active_low = 1, .desc = "SW2", .debounce_interval = 10 },
	{ .code = BTN_2, .gpio = GPIO_PD10, .active_low = 1, .desc = "SW3", .debounce_interval = 10 },
	{ .code = BTN_3, .gpio = GPIO_PD11, .active_low = 1, .desc = "SW4", .debounce_interval = 10 },
};

static struct gpio_keys_platform_data ucbf54x_keys_data = {
	.buttons = ucbf54x_buttons,
	.nbuttons = ARRAY_SIZE(ucbf54x_buttons),
};

static struct platform_device ucbf54x_keys_device = {
	.name = "gpio-keys",
	.id = -1,
	.dev.platform_data = &ucbf54x_keys_data,
};
#endif

#if IS_ENABLED(CONFIG_LEDS_GPIO)
static struct gpio_led ucbf54x_leds[] = {
	{ .name = "led1", .gpio = GPIO_PD12, .default_trigger = "heartbeat" },
	{ .name = "led2", .gpio = GPIO_PD13 },
	{ .name = "led3", .gpio = GPIO_PD14 },
	{ .name = "led4", .gpio = GPIO_PD15, .active_low = 1 },
};

static struct gpio_led_platform_data ucbf54x_leds_data = {
	.num_leds = ARRAY_SIZE(ucbf54x_leds),
	.leds = ucbf54x_leds,
};

static struct platform_device ucbf54x_leds_device = {
	.name = "leds-gpio",
	.id = -1,
	.dev.platform_data = &ucbf54x_leds_data,
};
#endif

static const unsigned int cclk_vlev_datasheet[] = {
	VRPAIR(VLEV_085, 150000000),
	VRPAIR(VLEV_090, 250000000),
	VRPAIR(VLEV_110, 276000000),
	VRPAIR(VLEV_115, 301000000),
	VRPAIR(VLEV_120, 525000000),
	VRPAIR(VLEV_125, 550000000),
	VRPAIR(VLEV_130, 600000000),
};

static struct bfin_dpmc_platform_data bfin_dmpc_vreg_data = {
	.tuple_tab = cclk_vlev_datasheet,
	.tabsize = ARRAY_SIZE(cclk_vlev_datasheet),
	.vr_settling_time = 25 /* us */,
};

static struct platform_device bfin_dpmc = {
	.name = "bfin dpmc",
	.dev.platform_data = &bfin_dmpc_vreg_data,
};

static struct platform_device *ucbf54x_devices[] __initdata = {
	&bfin_dpmc,
	&bfin_pinctrl_device,
	&bfin_pint0_device,
	&bfin_pint1_device,
	&bfin_pint2_device,
	&bfin_pint3_device,
	&bfin_gpa_device,
	&bfin_gpb_device,
	&bfin_gpc_device,
	&bfin_gpd_device,
	&bfin_gpe_device,
	&bfin_gpf_device,
	&bfin_gpg_device,
	&bfin_gph_device,
	&bfin_gpi_device,
	&bfin_gpj_device,
#if IS_ENABLED(CONFIG_RTC_DRV_BFIN)
	&rtc_device,
#endif
#if IS_ENABLED(CONFIG_SERIAL_BFIN)
#ifdef CONFIG_SERIAL_BFIN_UART0
	&bfin_uart0_device,
#endif
#ifdef CONFIG_SERIAL_BFIN_UART1
	&bfin_uart1_device,
#endif
#endif
#if IS_ENABLED(CONFIG_MTD_PHYSMAP)
	&ucbf54x_flash_device,
#endif
#if IS_ENABLED(CONFIG_SMSC911X)
	&smsc911x_device,
#endif
#if IS_ENABLED(CONFIG_I2C_BLACKFIN_TWI)
	&i2c_bfin_twi0_device,
	&i2c_bfin_twi1_device,
#endif
#if IS_ENABLED(CONFIG_KEYBOARD_GPIO)
	&ucbf54x_keys_device,
#endif
#if IS_ENABLED(CONFIG_LEDS_GPIO)
	&ucbf54x_leds_device,
#endif
};

/*
 * The environment of uCbootloader is a linked list in the NOR flash. All
 * pointers are absolute addresses inside of the environment sector.
 */
#define UCENV_START	(FLASH_BASE + FLASH_ENV_OFS)
#define UCENV_END	(UCENV_START + FLASH_ENV_SIZE)
#define UCENV_ERASED	0xffffffff
#define UCENV_WEAK	0x0001	/* can be overridden by a later entry */

/*
 * The serial number and the MAC address are written by the manufacturer to
 * the end of the boot loader sector. uCbootloader shows them together with
 * the variables, but they are only in the list if they got overridden.
 */
#define UCENV_FACTORY_MAC	(UCENV_START - 0x30)
#define UCENV_FACTORY_SERIAL	(UCENV_START - 0x18)
#define UCENV_FACTORY_LEN	0x18

struct ucenv_entry {
	u32 name;
	u32 value;
	u32 flags;
	u32 valid;		/* cleared if the variable was deleted */
	u32 next;
};

static const char * __init ucenv_string(u32 addr)
{
	const char *s = (const char *)addr;

	if (addr < UCENV_START || addr >= UCENV_END)
		return NULL;
	if (strnlen(s, UCENV_END - addr) == UCENV_END - addr)
		return NULL;
	return s;
}

static const char * __init ucenv_get(const char *name)
{
	const char *found = NULL;
	u32 addr = UCENV_START;
	int limit = FLASH_ENV_SIZE / sizeof(struct ucenv_entry);

	while (limit--) {
		const struct ucenv_entry *e = (const struct ucenv_entry *)addr;
		const char *s;

		if (addr < UCENV_START || (addr & 3) ||
		    addr > UCENV_END - sizeof(*e) || e->name == UCENV_ERASED)
			break;

		s = ucenv_string(e->name);
		if (s && e->valid && !strcmp(s, name)) {
			found = ucenv_string(e->value);
			if (!(e->flags & UCENV_WEAK))
				break;
		}
		addr = e->next;
	}

	return found;
}

static const char * __init ucenv_get_factory(const char *name, u32 addr)
{
	const char *s = ucenv_get(name);
	int i;

	if (s)
		return s;

	s = (const char *)addr;
	for (i = 0; i < UCENV_FACTORY_LEN && s[i]; i++)
		if (!isascii(s[i]) || !isprint(s[i]))
			return NULL;

	return i && i < UCENV_FACTORY_LEN ? s : NULL;
}

static void __init ucbf54x_setup_mac(void)
{
#if IS_ENABLED(CONFIG_SMSC911X)
	const char *s = ucenv_get_factory("HWADDR0", UCENV_FACTORY_MAC);
	u8 mac[ETH_ALEN];

	if (s && mac_pton(s, mac) && is_valid_ether_addr(mac))
		ether_addr_copy(smsc911x_config.mac, mac);
	else
		pr_warn("uCBF54x: no valid MAC address found\n");
#endif
}

/* The partitions are variables like _0=20040000:200000:RW */
static void __init ucbf54x_setup_partitions(void)
{
#if IS_ENABLED(CONFIG_MTD_PHYSMAP)
	struct mtd_partition parts[MAX_PARTS] = { };
	int i, n = 0;

	for (i = 0; i < MAX_PARTS; i++) {
		char var[3] = { '_', '0' + i, 0 };
		const char *s = ucenv_get(var);
		u32 base, size;

		if (!s || sscanf(s, "%x:%x", &base, &size) != 2)
			continue;
		if (base < UCENV_END || base >= FLASH_BASE + FLASH_SIZE ||
		    !size || size > FLASH_BASE + FLASH_SIZE - base) {
			pr_warn("uCBF54x: ignoring partition %s=%s\n", var, s);
			continue;
		}

		ucbf54x_part_names[n][0] = '0' + i;
		parts[n].name = ucbf54x_part_names[n];
		parts[n].offset = base - FLASH_BASE;
		parts[n].size = size;
		n++;
	}

	if (n) {
		memcpy(ucbf54x_partitions, parts, n * sizeof(parts[0]));
	} else {
		pr_info("uCBF54x: using the default flash partitions\n");
		n = 4;
	}

	memcpy(&ucbf54x_partitions[n], ucbf54x_fixed_partitions,
	       sizeof(ucbf54x_fixed_partitions));
	ucbf54x_flash_data.nr_parts = n + FIXED_PARTS;
#endif
}

/*
 * The module has an external watchdog, which resets the board if PH2 is not
 * toggled regularly. It can not be disabled, so keep it alive from a kernel
 * timer. This does not guard user space, use the on-chip watchdog for that.
 */
#define XWDT_PERIOD	msecs_to_jiffies(300)

static void ucbf54x_xwdt_ping(struct timer_list *t)
{
	static int level;

	level = !level;
	gpio_set_value(GPIO_PH2, level);
	mod_timer(t, jiffies + XWDT_PERIOD);
}

static DEFINE_TIMER(ucbf54x_xwdt_timer, ucbf54x_xwdt_ping);

/* This needs the GPIO driver, which is probed at arch_initcall time */
static int __init ucbf54x_xwdt_init(void)
{
	int ret;

	ret = gpio_request_one(GPIO_PH2, GPIOF_OUT_INIT_LOW, "external watchdog");
	if (ret) {
		pr_err("uCBF54x: no GPIO for the external watchdog: %d\n", ret);
		return ret;
	}

	ucbf54x_xwdt_ping(&ucbf54x_xwdt_timer);
	return 0;
}
arch_initcall_sync(ucbf54x_xwdt_init);

static int __init ucbf54x_init(void)
{
	const char *serial = ucenv_get_factory("SERIAL",
						UCENV_FACTORY_SERIAL);

	pr_info("uCBF54x: serial number %s\n", serial ?: "unknown");

	ucbf54x_setup_mac();
	ucbf54x_setup_partitions();

	pinctrl_register_mappings(bfin_pinmux_map,
				  ARRAY_SIZE(bfin_pinmux_map));

	return platform_add_devices(ucbf54x_devices,
				    ARRAY_SIZE(ucbf54x_devices));
}
arch_initcall(ucbf54x_init);

static struct platform_device *ucbf54x_early_devices[] __initdata = {
#if defined(CONFIG_SERIAL_BFIN_CONSOLE) || defined(CONFIG_EARLY_PRINTK)
#ifdef CONFIG_SERIAL_BFIN_UART0
	&bfin_uart0_device,
#endif
#ifdef CONFIG_SERIAL_BFIN_UART1
	&bfin_uart1_device,
#endif
#endif
};

void __init native_machine_early_platform_add_devices(void)
{
	pr_info("register early platform devices\n");
	early_platform_add_devices(ucbf54x_early_devices,
				   ARRAY_SIZE(ucbf54x_early_devices));
}
