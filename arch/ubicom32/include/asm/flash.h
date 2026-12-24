/*
 * arch/ubicom32/include/asm/flash.h
 *   Ubicom32 architecture generic FC helper
 *
 * Compatible with the following drivers:
 *	ubi32-fc
 *
 * (C) Copyright 2010, Ubicom, Inc.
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
 */
#ifndef __UBICOM32_FLASH_H__
#define __UBICOM32_FLASH_H__

#ifdef CONFIG_UBICOM32_MULTI_FLASH

/*
 * Use the following API if the board has more than one flash
 */
typedef void (*ubicom32_flash_select_fn)(void *appdata);

extern void ubicom32_flash_select(void *appdata);
extern void ubicom32_flash_unselect(void *appdata);

extern int __init ubicom32_flash_add(const char *device_name, int id, const void *pdata, size_t sz);
extern void __init ubicom32_flash_init(void);
extern void *ubicom32_flash_alloc(ubicom32_flash_select_fn select, ubicom32_flash_select_fn unselect, void *appdata);

#else // CONFIG_UBICOM32_MULTI_FLASH

/*
 * Use only the following API if the board has one NOR flash
 */
extern int __init ubicom32_flash_single_init(void);

#endif // CONFIG_UBICOM32_MULTI_FLASH

#endif
