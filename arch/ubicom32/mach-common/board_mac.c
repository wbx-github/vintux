// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/mach-common/board_mac.c
 *   Board MAC addresses for devices without per-unit addresses in their
 *   hardware (Ubicom NA interfaces, PCIe WLAN cards without a valid
 *   EEPROM address).
 *
 *   ethaddr=00:90:a9:12:34:56   eth0 = base, eth1 = base + 1,
 *                               wlan0 = base + 2, wlan1 = base + 3
 *
 * Licensed under the GNU GPL version 2.
 */
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/etherdevice.h>
#include <asm/board_mac.h>

/* Ubicom's default (development) address, as used by the NA driver */
static u8 board_mac_base[ETH_ALEN] = { 0x00, 0x03, 0x64, 0xf3, 0x6c, 0x09 };

static int __init board_mac_setup(char *str)
{
	unsigned int m[ETH_ALEN];
	int i;

	if (sscanf(str, "%x:%x:%x:%x:%x:%x", &m[0], &m[1], &m[2],
		   &m[3], &m[4], &m[5]) != ETH_ALEN) {
		printk(KERN_WARNING "ethaddr: invalid address '%s'\n", str);
		return 1;
	}
	for (i = 0; i < ETH_ALEN; i++)
		board_mac_base[i] = m[i];
	if (!is_valid_ether_addr(board_mac_base))
		printk(KERN_WARNING "ethaddr: '%s' is not a valid unicast address\n", str);
	return 1;
}
__setup("ethaddr=", board_mac_setup);

void ubicom32_board_mac(unsigned int idx, u8 *mac)
{
	u32 nic;

	memcpy(mac, board_mac_base, ETH_ALEN);
	/* add idx to the NIC specific part (lower 24 bits) */
	nic = (mac[3] << 16) | (mac[4] << 8) | mac[5];
	nic = (nic + idx) & 0xffffff;
	mac[3] = nic >> 16;
	mac[4] = nic >> 8;
	mac[5] = nic;
}
EXPORT_SYMBOL(ubicom32_board_mac);
