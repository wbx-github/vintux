// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (C) 2004-2006 Atmel Corporation
 */

#include <linux/delay.h>
#include <linux/etherdevice.h>
#include <linux/export.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/initrd.h>
#include <linux/ioport.h>
#include <linux/kernel.h>
#include <linux/memblock.h>
#include <linux/mm.h>
#include <linux/of.h>
#include <linux/of_fdt.h>
#include <linux/pfn.h>
#include <linux/root_dev.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <uapi/linux/mount.h>

#include <asm/pgtable.h>
#include <asm/processor.h>
#include <asm/sections.h>
#include <asm/setup.h>

struct avr32_cpuinfo boot_cpu_data;
EXPORT_SYMBOL(boot_cpu_data);

/* Initialized by head.S, if the boot loader has passed it */
struct tag *bootloader_tags __initdata;

#define MAX_MACB	2
static u8 mac_addr[MAX_MACB][ETH_ALEN] __initdata;

static struct resource kernel_data = {
	.name	= "Kernel data",
	.flags	= IORESOURCE_SYSTEM_RAM,
};

static struct resource kernel_code = {
	.name	= "Kernel code",
	.flags	= IORESOURCE_SYSTEM_RAM,
};

static struct resource kernel_bss = {
	.name	= "Kernel bss",
	.flags	= IORESOURCE_SYSTEM_RAM,
};

static void __init resource_init(void)
{
	phys_addr_t start, end;
	u64 i;

	kernel_code.start = __pa(_stext);
	kernel_code.end = __pa(_etext) - 1;
	kernel_data.start = __pa(_sdata);
	kernel_data.end = __pa(_edata) - 1;
	kernel_bss.start = __pa(__bss_start);
	kernel_bss.end = __pa(__bss_stop) - 1;

	for_each_mem_range(i, &start, &end) {
		struct resource *res;

		res = memblock_alloc_or_panic(sizeof(*res), SMP_CACHE_BYTES);
		res->name = "System RAM";
		res->start = start;
		res->end = end - 1;
		res->flags = IORESOURCE_SYSTEM_RAM | IORESOURCE_BUSY;
		request_resource(&iomem_resource, res);

		if (kernel_code.start >= start && kernel_bss.end < end) {
			request_resource(res, &kernel_code);
			request_resource(res, &kernel_data);
			request_resource(res, &kernel_bss);
		}
	}
}

/* mem=size limits the amount of memory */
static phys_addr_t memory_limit __initdata = PHYS_ADDR_MAX;

static int __init early_mem(char *p)
{
	if (!p)
		return -EINVAL;

	memory_limit = memparse(p, &p);
	return 0;
}
early_param("mem", early_mem);

/*
 * The tags of the boot loader come before what is in the device tree. The
 * clocks (ATAG_CLOCK) are read from the registers of the power manager.
 */
static void __init parse_tags(struct tag *t)
{
	bool have_mem = false;

	for (; t->hdr.tag != ATAG_NONE && t->hdr.size; t = tag_next(t)) {
		switch (t->hdr.tag) {
		case ATAG_CORE:
			if (t->hdr.size > 2) {
				if (!(t->u.core.flags & 1))
					root_mountflags &= ~MS_RDONLY;
				if (t->u.core.rootdev)
					ROOT_DEV = new_decode_dev(t->u.core.rootdev);
			}
			break;
		case ATAG_MEM:
			/*
			 * Ignore zero-sized entries. If we're running
			 * standalone, the SDRAM code may emit such entries if
			 * something goes wrong...
			 */
			if (!t->u.mem_range.size)
				break;
			if (!have_mem)
				memblock_remove(0, PHYS_ADDR_MAX);
			have_mem = true;
			memblock_add(t->u.mem_range.addr, t->u.mem_range.size);
			break;
		case ATAG_CMDLINE:
			if (!IS_ENABLED(CONFIG_CMDLINE_FORCE) &&
			    t->u.cmdline.cmdline[0])
				strscpy(boot_command_line, t->u.cmdline.cmdline,
					COMMAND_LINE_SIZE);
			break;
#ifdef CONFIG_BLK_DEV_INITRD
		case ATAG_RDIMG:
			if (phys_initrd_size) {
				pr_warn("Only the first initrd image will be used\n");
				break;
			}
			phys_initrd_start = t->u.mem_range.addr;
			phys_initrd_size = t->u.mem_range.size;
			break;
#endif
		case ATAG_RSVD_MEM:
			memblock_reserve(t->u.mem_range.addr,
					 t->u.mem_range.size);
			break;
		case ATAG_ETHERNET:
			if (t->u.ethernet.mac_index < MAX_MACB)
				memcpy(mac_addr[t->u.ethernet.mac_index],
				       t->u.ethernet.hw_address, ETH_ALEN);
			break;
		case ATAG_CLOCK:
		case ATAG_BOARDINFO:
			break;
		default:
			pr_warn("Ignoring unrecognised tag 0x%08x\n",
				t->hdr.tag);
		}
	}
}

static void __init setup_memory(void)
{
	memblock_reserve(__pa(_text), _end - _text);

	/*
	 * Lowmem is memory that can be addressed directly through P1/P2, and
	 * there is no support for HIGHMEM.
	 */
	memblock_remove(HIGHMEM_START, PHYS_ADDR_MAX - HIGHMEM_START);
	if (memory_limit != PHYS_ADDR_MAX)
		memblock_enforce_memory_limit(memory_limit);

	if (!memblock_is_region_memory(__pa(_text), _end - _text))
		panic("The kernel is not in the memory\n");

	reserve_initrd_mem();
	early_init_fdt_scan_reserved_mem();

	min_low_pfn = PFN_UP(memblock_start_of_DRAM());
	max_low_pfn = PFN_DOWN(memblock_end_of_DRAM());
	max_pfn = max_low_pfn;

	memblock_dump_all();
}

void __init setup_arch(char **cmdline_p)
{
	setup_initial_init_mm(_stext, _etext, _edata, _end);

	/* until the real clock rate is known, better too large than too small */
	loops_per_jiffy = 200000000 / HZ;

	if (!early_init_dt_scan(__dtb_start, __pa(__dtb_start)))
		panic("The built-in device tree is not valid\n");
	if (bootloader_tags)
		parse_tags(bootloader_tags);

	setup_processor();

	*cmdline_p = boot_command_line;
	parse_early_param();

	setup_memory();
	paging_init();
	resource_init();

	unflatten_device_tree();
}

/* Tell the ethernet driver the addresses from the tag list */
static int __init ethernet_tags_init(void)
{
	unsigned int i;

	for (i = 0; i < MAX_MACB; i++) {
		char alias[] = "ethernetX";
		struct device_node *np;
		struct property *prop;

		if (!is_valid_ether_addr(mac_addr[i]))
			continue;

		alias[sizeof(alias) - 2] = '0' + i;
		np = of_find_node_by_path(alias);
		if (!np)
			continue;

		prop = kzalloc(sizeof(*prop) + ETH_ALEN, GFP_KERNEL);
		if (prop) {
			prop->name = "local-mac-address";
			prop->length = ETH_ALEN;
			prop->value = prop + 1;
			memcpy(prop->value, mac_addr[i], ETH_ALEN);
			if (of_update_property(np, prop))
				kfree(prop);
		}
		of_node_put(np);
	}

	return 0;
}
core_initcall(ethernet_tags_init);
