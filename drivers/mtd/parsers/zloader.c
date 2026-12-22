/*
 * zloader.c - zLoader partitioning support for CA8-based devices
 *
 * Copyright (C) 2009 Lukas Kuna, Evkanet, s.r.o.
 * Copyright (C) 2012 Gabor Dee, dtech(.hu)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  
 */

#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/init.h>
#include <linux/vmalloc.h>
#include <linux/module.h>
#include <linux/version.h>

#include <linux/mtd/mtd.h>
#include <linux/mtd/partitions.h>
#include <zboard.h> /* zLoader header for CA8 devices */

/* zLoader partition indices */
enum zloader_part_index
{
    ZLOADER_PART_BOARDCONFIG = 0,
    ZLOADER_PART_LOADER,
    ZLOADER_PART_KERNEL,
    ZLOADER_PART_ROOTFS,
    ZLOADER_PART_FWCF,
    ZLOADER_PART_BOARDDATA,
    ZLOADER_PART_FIRMWARE,
};

/* Template for partitions (do not modify) */
static const struct mtd_partition zloader_parts_template[] = {
    { .name = "boardconfig", .offset = 0, .size = 0x2000, .mask_flags = 0 },
    { .name = "loader",      .offset = 0, .size = 0x50000, .mask_flags = 0 },
    { .name = "kernel",      .offset = 0x50000, .size = 0x100000, .mask_flags = 0 },
    { .name = "rootfs",      .offset = 0x150000, .size = 0x280000, .mask_flags = 0 },
    { .name = "fwcf",        .offset = 0x3E0000, .size = 0x10000, .mask_flags = 0 },
    { .name = "boarddata",   .offset = 0x3F0000, .size = 0x10000, .mask_flags = 0 },
    { .name = "firmware",    .offset = 0x50000, .size = 0x3A0000, .mask_flags = MTD_WRITEABLE },
};

static int zloader_parse_partitions(struct mtd_info *master,
                                    const struct mtd_partition **pparts,
                                    struct mtd_part_parser_data *data)
{
    struct zboard_kernel_info *kernel_info;
    char *board_string;
    char *buf;
    int ret, blocks;
    size_t retlen;
    struct zboard_device *dev;

    struct mtd_partition *parts;

    printk(KERN_NOTICE "Partition Parser for CA8-based devices (C) 2012 dtech(.hu)\n");

    /* Allocate buffer for boardconfig */
    buf = vmalloc(zloader_parts_template[ZLOADER_PART_BOARDCONFIG].size);
    if (!buf)
        return -ENOMEM;

    /* Read board config safely */
    ret = mtd_read(master, 0,
                   zloader_parts_template[ZLOADER_PART_BOARDCONFIG].size,
                   &retlen, buf);
    if (ret || retlen != zloader_parts_template[ZLOADER_PART_BOARDCONFIG].size) {
        vfree(buf);
        return -EIO;
    }

    kernel_info = (struct zboard_kernel_info *)(buf + ZBOARD_KERNEL_INFO_OFFSET);
    board_string = buf + ZBOARD_BOARD_STRING_OFFSET;

    /* Search for known boards */
    for (dev = zboard_devices; dev->device_name; dev++) {
        if (strcmp(dev->board_string, board_string) == 0)
            break;
    }

    if (dev->device_name) {
        printk(KERN_NOTICE "zLoader: supported device found: %s\n", dev->device_name);
    } else {
        printk(KERN_NOTICE "zLoader: No supported device found...\n");
        vfree(buf);
        *pparts = NULL;
        return 0;
    }

    /* Allocate partitions dynamically */
    parts = kcalloc(ARRAY_SIZE(zloader_parts_template),
                    sizeof(*parts), GFP_KERNEL);
    if (!parts) {
        vfree(buf);
        return -ENOMEM;
    }

    memcpy(parts, zloader_parts_template, sizeof(zloader_parts_template));

    /* Recalculate kernel size from zboard info */
    parts[ZLOADER_PART_KERNEL].size = be32_to_cpu(kernel_info->kernel_length);
    blocks = 0;
    while ((blocks * master->erasesize) < parts[ZLOADER_PART_KERNEL].size)
        blocks++;
    parts[ZLOADER_PART_KERNEL].size = blocks * master->erasesize;

    printk(KERN_NOTICE "zLoader: kernel length = 0x%x, crc = 0x%x.\n",
           be32_to_cpu(kernel_info->kernel_length),
           be32_to_cpu(kernel_info->kernel_crc));

    /* rootfs size = remaining space */
    parts[ZLOADER_PART_ROOTFS].offset = parts[ZLOADER_PART_KERNEL].offset +
                                       parts[ZLOADER_PART_KERNEL].size;
    parts[ZLOADER_PART_ROOTFS].size = master->size -
                                      parts[ZLOADER_PART_LOADER].size -
                                      parts[ZLOADER_PART_KERNEL].size -
                                      parts[ZLOADER_PART_FWCF].size -
                                      parts[ZLOADER_PART_BOARDDATA].size;

    /* firmware partition */
    parts[ZLOADER_PART_FIRMWARE].offset = parts[ZLOADER_PART_KERNEL].offset;
    parts[ZLOADER_PART_FIRMWARE].size = parts[ZLOADER_PART_KERNEL].size +
                                        parts[ZLOADER_PART_ROOTFS].size;

    /* boarddata offset after rootfs */
    parts[ZLOADER_PART_BOARDDATA].offset = parts[ZLOADER_PART_ROOTFS].offset +
                                          parts[ZLOADER_PART_ROOTFS].size +
					  parts[ZLOADER_PART_FWCF].size;

    *pparts = parts;
    vfree(buf);
    ret = ARRAY_SIZE(zloader_parts_template);
    return ret;
}

static struct mtd_part_parser zloader_parser = {
    .owner    = THIS_MODULE,
    .parse_fn = zloader_parse_partitions,
    .name     = "zLoader",
};

static int __init zloader_parser_init(void)
{
    return register_mtd_parser(&zloader_parser);
}

static void __exit zloader_parser_exit(void)
{
    deregister_mtd_parser(&zloader_parser);
}

module_init(zloader_parser_init);
module_exit(zloader_parser_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Lukas Kuna <valxdater@seznam.cz>");
MODULE_AUTHOR("Gabor Dee <dtech@dtech.hu>");
MODULE_DESCRIPTION("zLoader partitioning support for CA8-based devices");

