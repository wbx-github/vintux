/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Arcturus Networks uCbootloader system call interface (uCbootstrap).
 *
 * The bootloader stays resident below CONFIG_KERNELBASE and is entered
 * with trap #2: call number in %d0, arguments in %d1 and up, result in %d0.
 */
#ifndef _ASM_M68K_UCBOOTSTRAP_H
#define _ASM_M68K_UCBOOTSTRAP_H

#include <linux/types.h>

#define UCBOOT_VECTOR		34	/* trap #2 */

#define UCBOOT_GETHWADDR	12
#define UCBOOT_GETBENV		14
#define UCBOOT_SETPMASK		16

/* environment access mask for UCBOOT_SETPMASK */
#define UCBOOT_BOOT_READ	0x0002
#define UCBOOT_BOOT_WRITE	0x0004
#define UCBOOT_SUPER_READ	0x0020
#define UCBOOT_USER_READ	0x0200
#define UCBOOT_USER_WRITE	0x0400
#define UCBOOT_PMASK_DEFAULT	(UCBOOT_BOOT_READ | UCBOOT_BOOT_WRITE | \
				 UCBOOT_USER_READ | UCBOOT_USER_WRITE)

const char *ucboot_getenv(const char *name);
void ucboot_setpmask(unsigned int mask);
bool ucboot_get_hwaddr(int port, u8 *mac);
void ucboot_init_cmdline(char *commandp, int size);
void ucboot_init_console(void);

#endif /* _ASM_M68K_UCBOOTSTRAP_H */
