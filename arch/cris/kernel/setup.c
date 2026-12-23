// SPDX-License-Identifier: GPL-2.0
/*
 *
 *  linux/arch/cris/kernel/setup.c
 *
 *  Copyright (C) 1995  Linus Torvalds
 *  Copyright (c) 2001  Axis Communications AB
 */

/*
 * This file handles the architecture-dependent parts of initialization
 */

#include <linux/init.h>
#include <linux/mm.h>
#include <linux/memblock.h>
#include <linux/pgtable.h>
#include <linux/seq_file.h>
#include <linux/utsname.h>
#include <linux/pfn.h>
#include <linux/of.h>
#include <linux/of_fdt.h>
#include <asm/setup.h>
#include <arch/system.h>
#include <asm/sections.h>
#include <asm/traps.h>

char __initdata cris_command_line[COMMAND_LINE_SIZE] = { 0, };

extern char text_start; /* set by the linker script */
extern char dram_end;

extern unsigned long romfs_start, romfs_length, romfs_in_flash; /* from head.S */


/* This mainly sets up the memory area, and can be really confusing.
 *
 * The physical DRAM is virtually mapped into dram_start to dram_end
 * (usually c0000000 to c0000000 + DRAM size). The physical address is
 * given by the macro __pa().
 *
 * In this DRAM, the kernel code and data is loaded, in the beginning.
 * It really starts at c0004000 to make room for some special pages -
 * the start address is text_start. The kernel data ends at _end. After
 * this the ROM filesystem is appended (if there is any).
 *
 * Between this address and dram_end, we have RAM pages usable to the
 * boot code and the system.
 *
 */

void __init setup_arch(char **cmdline_p)
{
	unsigned long memory_start;

	/* register an initial console printing routine for printk's */

	init_etrax_debug();

	/* we should really poll for DRAM size! */

	high_memory = (void *)&dram_end;

	if (romfs_in_flash || !romfs_length) {
		/* if we have the romfs in flash, or if there is no rom filesystem,
		 * our free area starts directly after the BSS
		 */
		memory_start = (unsigned long) &_end;
	} else {
		/* otherwise the free area starts after the ROM filesystem */
		printk("ROM fs in RAM, size %lu bytes\n", romfs_length);
		memory_start = romfs_start + romfs_length;
	}

	setup_initial_init_mm(&text_start, _etext, _edata, _end);

	/*
	 * All of the DRAM is in the linear mapping.  Everything up to
	 * memory_start (exception vectors, swapper_pg_dir, the kernel and a
	 * root fs behind it) is in use, the rest is free.
	 */
	memblock_add(__pa(PAGE_OFFSET), (unsigned long)high_memory - PAGE_OFFSET);
	memblock_reserve(__pa(PAGE_OFFSET), PAGE_ALIGN(memory_start) - PAGE_OFFSET);

	min_low_pfn = PFN_UP(memblock_start_of_DRAM());
	max_low_pfn = PFN_DOWN(memblock_end_of_DRAM());
	max_pfn = max_low_pfn;

#ifdef CONFIG_OF
	early_init_dt_scan(__dtb_start, __pa(__dtb_start));
	unflatten_and_copy_device_tree();
#endif

	/* paging_init() sets up the MMU */

	paging_init();

	*cmdline_p = cris_command_line;

#ifdef CONFIG_ETRAX_CMDLINE
	if (!cris_command_line[0])
		strscpy(cris_command_line, CONFIG_ETRAX_CMDLINE, COMMAND_LINE_SIZE);
#endif

	/* Save command line for future references. */
	strscpy(boot_command_line, cris_command_line, COMMAND_LINE_SIZE);

	/* give credit for the CRIS port */
	show_etrax_copyright();

	/* Setup utsname */
	strscpy(init_utsname()->machine, cris_machine_name);
}

#ifdef CONFIG_PROC_FS
static void *c_start(struct seq_file *m, loff_t *pos)
{
	return *pos < nr_cpu_ids ? (void *)(int)(*pos + 1) : NULL;
}

static void *c_next(struct seq_file *m, void *v, loff_t *pos)
{
	++*pos;
	return c_start(m, pos);
}

static void c_stop(struct seq_file *m, void *v)
{
}

const struct seq_operations cpuinfo_op = {
	.start = c_start,
	.next  = c_next,
	.stop  = c_stop,
	.show  = show_cpuinfo,
};
#endif /* CONFIG_PROC_FS */
