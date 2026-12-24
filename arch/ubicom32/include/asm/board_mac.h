/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * arch/ubicom32/include/asm/board_mac.h
 *   Board MAC addresses: base address from the "ethaddr=" kernel
 *   parameter (default: Ubicom's development address), interface n
 *   gets base + n (eth0, eth1, wlan0, wlan1, ...).
 *
 * Licensed under the GNU GPL version 2.
 */
#ifndef _ASM_UBICOM32_BOARD_MAC_H
#define _ASM_UBICOM32_BOARD_MAC_H

#include <linux/types.h>

extern void ubicom32_board_mac(unsigned int idx, u8 *mac);

#endif /* _ASM_UBICOM32_BOARD_MAC_H */
