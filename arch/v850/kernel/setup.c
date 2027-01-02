// SPDX-License-Identifier: GPL-2.0
/*
 * Arch-dependent initialization functions
 *
 *  Copyright (C) 2001,02,03,05,06  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03,05,06  Miles Bader <miles@gnu.org>
 */

#include <linux/delay.h>
#include <linux/init.h>
#include <linux/memblock.h>
#include <linux/mm.h>
#include <linux/seq_file.h>
#include <linux/string.h>

#include <asm/machdep.h>
#include <asm/pgtable.h>
#include <asm/sections.h>
#include <asm/setup.h>

void __init setup_arch(char **cmdline_p)
{
	strscpy(boot_command_line, CONFIG_CMDLINE, COMMAND_LINE_SIZE);
	*cmdline_p = boot_command_line;

	mach_early_setup();

	setup_initial_init_mm(_stext, _etext, _edata, _end);

	pr_info("CPU: %s\nPlatform: %s\n", CPU_MODEL_LONG, PLATFORM_LONG);

	parse_early_param();

	memblock_add(RAM_ADDR, RAM_SIZE);
	memblock_reserve(__pa(_text), _end - _text);

	paging_init();
}

static int show_cpuinfo(struct seq_file *m, void *v)
{
	seq_printf(m, "CPU-Family:\tv850\n"
		   "CPU-Arch:\t%s\n"
		   "CPU-Model:\t%s (%s)\n"
		   "BogoMips:\t%lu.%02lu\n"
		   "Platform:\t%s (%s)\n",
		   CPU_ARCH, CPU_MODEL, CPU_MODEL_LONG,
		   loops_per_jiffy / (500000 / HZ),
		   (loops_per_jiffy / (5000 / HZ)) % 100,
		   PLATFORM, PLATFORM_LONG);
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
