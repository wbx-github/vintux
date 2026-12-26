/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Access to the devices of the serial console before the driver model is up
 */

#ifndef _ASM_BLACKFIN_EARLY_PLATFORM_H
#define _ASM_BLACKFIN_EARLY_PLATFORM_H

struct console;
struct platform_device;

extern void early_platform_add_devices(struct platform_device **devs, int num);
extern struct platform_device *bfin_early_platform_device(const char *name,
							  int id);
extern struct console *bfin_earlyserial_init(unsigned int port,
					     unsigned int cflag);
extern void native_machine_early_platform_add_devices(void);

#endif
