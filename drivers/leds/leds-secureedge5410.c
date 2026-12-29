// SPDX-License-Identifier: GPL-2.0-only
/*
 * LED driver for the SnapGear SH boards (SecureEdge5410, SME575/SG575)
 *
 * The front LEDs are connected to a write-only 16 bit port, which is shared
 * with other functions. The LEDs are active low.
 */
#include <linux/init.h>
#include <linux/leds.h>
#include <linux/spinlock.h>
#include <linux/types.h>
#include <mach/secureedge5410.h>

#define SECUREEDGE_LED_POWER		BIT(0)
#define SECUREEDGE_LED_HEARTBEAT	BIT(1)
#define SECUREEDGE_LED_LAN		BIT(2)
#define SECUREEDGE_LED_WAN		BIT(3)
#define SECUREEDGE_LED_CONSOLE		BIT(4)
#define SECUREEDGE_LED_ONLINE		BIT(5)
#define SECUREEDGE_LED_VPN		BIT(6)
#define SECUREEDGE_LED_DMZ		BIT(13)
#define SECUREEDGE_LED_ALL		0x207f

/* value the boot loader leaves in the port, it can not be read back */
#define SECUREEDGE_IOPORT_BOOT		0x00fe

struct secureedge5410_led {
	struct led_classdev cdev;
	unsigned short mask;
};

static DEFINE_SPINLOCK(secureedge5410_led_lock);

static void secureedge5410_led_set(struct led_classdev *cdev,
				   enum led_brightness brightness)
{
	struct secureedge5410_led *led =
		container_of(cdev, struct secureedge5410_led, cdev);
	unsigned long flags;

	spin_lock_irqsave(&secureedge5410_led_lock, flags);
	SECUREEDGE_WRITE_IOPORT(brightness ? 0 : led->mask, led->mask);
	spin_unlock_irqrestore(&secureedge5410_led_lock, flags);
}

#define SECUREEDGE_LED(_name, _mask, _trigger)			\
	{							\
		.cdev = {					\
			.name = "snapgear::" _name,		\
			.max_brightness = 1,			\
			.brightness_set = secureedge5410_led_set, \
			.default_trigger = _trigger,		\
		},						\
		.mask = _mask,					\
	}

static struct secureedge5410_led secureedge5410_leds[] = {
	SECUREEDGE_LED("power", SECUREEDGE_LED_POWER, NULL),
	SECUREEDGE_LED("heartbeat", SECUREEDGE_LED_HEARTBEAT, "heartbeat"),
	SECUREEDGE_LED("lan", SECUREEDGE_LED_LAN, NULL),
	SECUREEDGE_LED("wan", SECUREEDGE_LED_WAN, NULL),
	SECUREEDGE_LED("dmz", SECUREEDGE_LED_DMZ, NULL),
	SECUREEDGE_LED("serial", SECUREEDGE_LED_CONSOLE, NULL),
	SECUREEDGE_LED("online", SECUREEDGE_LED_ONLINE, NULL),
	SECUREEDGE_LED("vpn", SECUREEDGE_LED_VPN, NULL),
};

static int __init secureedge5410_leds_init(void)
{
	unsigned long flags;
	int i, ret;

	/* only power is on, the boot loader leaves the DMZ LED on as well */
	spin_lock_irqsave(&secureedge5410_led_lock, flags);
	secureedge5410_ioport = SECUREEDGE_IOPORT_BOOT;
	SECUREEDGE_WRITE_IOPORT(SECUREEDGE_LED_ALL & ~SECUREEDGE_LED_POWER,
				SECUREEDGE_LED_ALL);
	spin_unlock_irqrestore(&secureedge5410_led_lock, flags);
	secureedge5410_leds[0].cdev.brightness = 1;

	for (i = 0; i < ARRAY_SIZE(secureedge5410_leds); i++) {
		ret = led_classdev_register(NULL, &secureedge5410_leds[i].cdev);
		if (ret) {
			while (--i >= 0)
				led_classdev_unregister(&secureedge5410_leds[i].cdev);
			return ret;
		}
	}

	return 0;
}
device_initcall(secureedge5410_leds_init);
