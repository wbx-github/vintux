// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * (C) Copyright 2007
 *     Theobroma Systems <www.theobroma-systems.com>
 *
 * This file handles the architecture-dependent parts of system setup.
 */

#include <linux/delay.h>
#include <linux/init.h>
#include <linux/initrd.h>
#include <linux/linkage.h>
#include <linux/memblock.h>
#include <linux/mm.h>
#include <linux/of_fdt.h>
#include <linux/seq_file.h>
#include <linux/start_kernel.h>
#include <linux/string.h>

#include <asm/sections.h>
#include <asm/setup.h>

extern char __dtb_builtin[];

unsigned long memory_start;
EXPORT_SYMBOL(memory_start);
unsigned long memory_end;
EXPORT_SYMBOL(memory_end);

static const char *boot_cmdline __initdata;

asmlinkage void lm32_start_kernel(const char *cmdline, unsigned long initrd,
				  unsigned long initrd_e);
void __init paging_init(void);

asmlinkage __visible void __init lm32_start_kernel(const char *cmdline,
						   unsigned long initrd,
						   unsigned long initrd_e)
{
	boot_cmdline = cmdline;
#ifdef CONFIG_BLK_DEV_INITRD
	if (initrd && initrd < initrd_e) {
		initrd_start = initrd;
		initrd_end = initrd_e;
		initrd_below_start_ok = 1;
	}
#endif
	start_kernel();
}

static void __init setup_memory(void)
{
	memory_start = memblock_start_of_DRAM();
	memory_end = memblock_end_of_DRAM() & PAGE_MASK;

	if (__pa(_text) < memory_start || __pa(_end) > memory_end)
		panic("The kernel is not in the memory of the device tree\n");

	memblock_reserve(__pa(_text), _end - _text);

#ifdef CONFIG_BLK_DEV_INITRD
	if (initrd_start) {
		if (initrd_start < memory_start || initrd_end > memory_end ||
		    initrd_start < __pa(_end)) {
			pr_err("initrd (0x%lx-0x%lx) overlaps the kernel or is not in memory - disabled\n",
			       initrd_start, initrd_end);
			initrd_start = initrd_end = 0;
		} else {
			memblock_reserve(initrd_start,
					 initrd_end - initrd_start);
		}
	}
#endif

	early_init_fdt_reserve_self();
	early_init_fdt_scan_reserved_mem();

	min_low_pfn = PFN_UP(memory_start);
	max_low_pfn = PFN_DOWN(memory_end);
	max_pfn = max_low_pfn;

	memblock_dump_all();
}

void __init setup_arch(char **cmdline_p)
{
	if (!early_init_dt_scan(__dtb_builtin, __pa(__dtb_builtin)))
		panic("The built-in device tree is not valid\n");

	/* a command line from the boot loader overrides the device tree's */
	if (!IS_ENABLED(CONFIG_CMDLINE_FORCE) && boot_cmdline && *boot_cmdline)
		strscpy(boot_command_line, boot_cmdline, COMMAND_LINE_SIZE);

	*cmdline_p = boot_command_line;

	setup_initial_init_mm(_stext, _etext, _edata, _end);

#ifdef CONFIG_SERIAL_EARLYCON
	if (IS_ENABLED(CONFIG_EARLY_PRINTK))
		early_init_dt_scan_chosen_stdout();
#endif
	parse_early_param();

	setup_memory();
	paging_init();
	unflatten_and_copy_device_tree();
}

static int show_cpuinfo(struct seq_file *m, void *v)
{
	unsigned long cfg;

	asm volatile("rcsr	%0, CFG" : "=r" (cfg));

	seq_printf(m, "CPU:\t\tlm32\n"
		      "Revision:\t%lu\n"
		      "MMU:\t\tnone\n"
		      "FPU:\t\tnone\n"
		      "BogoMips:\t%lu.%02lu\n"
		      "Calibration:\t%lu loops\n",
		   cfg >> 26,
		   loops_per_jiffy / (500000 / HZ),
		   (loops_per_jiffy / (5000 / HZ)) % 100,
		   loops_per_jiffy * HZ);
	return 0;
}

static void *c_start(struct seq_file *m, loff_t *pos)
{
	return *pos < 1 ? (void *)1 : NULL;
}

static void *c_next(struct seq_file *m, void *v, loff_t *pos)
{
	++*pos;
	return NULL;
}

static void c_stop(struct seq_file *m, void *v)
{
}

const struct seq_operations cpuinfo_op = {
	.start	= c_start,
	.next	= c_next,
	.stop	= c_stop,
	.show	= show_cpuinfo,
};
