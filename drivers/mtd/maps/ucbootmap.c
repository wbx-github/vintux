// SPDX-License-Identifier: GPL-2.0
/*
 * NOR flash map for boards running the Arcturus Networks uCbootloader.
 *
 * Flash geometry and partitions come from the bootloader environment:
 * FLASHn_BASE, FLASHn_SIZE, FLASHn_BUS_WIDTH and _0, _1, .. _v with
 * "base:size:RW" or "base:size:RO" in hex.
 *
 * physmap can not be used: the flash is at physical address 0, which
 * ioremap() returns as NULL on nommu.
 *
 * Based on uCbootmap.c and uCbootpart.c,
 * Copyright (c) 2004-2015 Arcturus Networks Inc.
 */

#include <linux/init.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mtd/map.h>
#include <linux/mtd/mtd.h>
#include <linux/mtd/partitions.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <asm/ucbootstrap.h>

#define UCBOOT_MAX_FLASH	2
#define UCBOOT_MAX_PARTS	32

static struct map_info ucboot_map[UCBOOT_MAX_FLASH] = {
	{ .name = "flash0" },
	{ .name = "flash1" },
};

static bool __init ucboot_flash_param(int nr, const char *what, int base,
				      unsigned long *val)
{
	char name[24];
	const char *p;

	snprintf(name, sizeof(name), "FLASH%d_%s", nr, what);
	p = ucboot_getenv(name);

	return p && !kstrtoul(p, base, val);
}

static bool __init ucboot_flash_info(int nr, struct map_info *map)
{
	unsigned long base, size, width;
	bool ok;

	/* these variables are only readable for the supervisor */
	ucboot_setpmask(UCBOOT_SUPER_READ);
	ok = ucboot_flash_param(nr, "BASE", 16, &base) &&
	     ucboot_flash_param(nr, "SIZE", 16, &size) &&
	     ucboot_flash_param(nr, "BUS_WIDTH", 10, &width);
	ucboot_setpmask(UCBOOT_PMASK_DEFAULT);

	if (!ok || !size || !map_bankwidth_supported(width / 8))
		return false;

	map->phys = base;
	map->size = size;
	map->bankwidth = width / 8;
	map->virt = (void __iomem *)base;	/* nommu, may be 0 */
	return true;
}

static int __init ucboot_parse_parts(struct mtd_info *mtd,
				     struct map_info *map,
				     struct mtd_partition *parts)
{
	static const char id[] __initconst = "0123456789abcdefghijklmnopqrstuv";
	unsigned int base, size;
	char name[3] = "_";
	char perm[4];
	const char *p;
	int i, n = 0;

	for (i = 0; i < UCBOOT_MAX_PARTS; i++) {
		name[1] = id[i];
		p = ucboot_getenv(name);
		if (!p || sscanf(p, "%x:%x:%3s", &base, &size, perm) != 3)
			continue;
		if (base < map->phys || base - map->phys >= mtd->size)
			continue;

		parts[n].name = kasprintf(GFP_KERNEL, "%c", id[i]);
		if (!parts[n].name)
			break;
		parts[n].offset = base - map->phys;
		parts[n].size = size;
		if (strcmp(perm, "RW"))
			parts[n].mask_flags = MTD_WRITEABLE;
		n++;
	}

	return n;
}

static int __init ucboot_map_init(void)
{
	struct mtd_partition *parts;
	int i, n, found = 0;

	parts = kcalloc(UCBOOT_MAX_PARTS, sizeof(*parts), GFP_KERNEL);
	if (!parts)
		return -ENOMEM;

	for (i = 0; i < UCBOOT_MAX_FLASH; i++) {
		struct map_info *map = &ucboot_map[i];
		struct mtd_info *mtd;

		if (!ucboot_flash_info(i, map))
			continue;

		simple_map_init(map);
		mtd = do_map_probe("cfi_probe", map);
		if (!mtd) {
			pr_warn("ucbootmap: no CFI flash at %pa\n", &map->phys);
			continue;
		}
		mtd->owner = THIS_MODULE;

		memset(parts, 0, UCBOOT_MAX_PARTS * sizeof(*parts));
		n = ucboot_parse_parts(mtd, map, parts);
		if (mtd_device_register(mtd, parts, n))
			map_destroy(mtd);
		else
			found++;

		/* names are copied when the partitions are registered */
		while (n--)
			kfree(parts[n].name);
	}

	kfree(parts);
	return found ? 0 : -ENODEV;
}
device_initcall(ucboot_map_init);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MTD map driver for Arcturus Networks uCbootloader");
