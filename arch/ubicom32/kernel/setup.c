// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/kernel/setup.c
 *   Ubicom32 architecture-dependent parts of system setup.
 *
 * (C) Copyright 2009, Ubicom, Inc.
 * Copyright (C) 1999-2007  Greg Ungerer (gerg@snapgear.com)
 * Copyright (C) 1998,1999  D. Jeff Dionne <jeff@uClinux.org>
 * Copyleft  ()) 2000       James D. Schettine {james@telos-systems.com}
 * Copyright (C) 1998       Kenneth Albanowski <kjahds@kjahds.com>
 * Copyright (C) 1995       Hamish Macdonald
 * Copyright (C) 2000       Lineo Inc. (www.lineo.com)
 * Copyright (C) 2001	    Lineo, Inc. <www.lineo.com>
 * 68VZ328 Fixes/support    Evan Stawnyczy <e@lineo.ca>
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
 *
 * Ubicom32 implementation derived from (with many thanks):
 *   arch/m68knommu
 *   arch/blackfin
 *   arch/parisc
 */

#include <linux/console.h>
#include <linux/export.h>
#include <linux/init.h>
#include <linux/initrd.h>
#include <linux/kernel.h>
#include <linux/memblock.h>
#include <linux/mm.h>
#include <linux/sizes.h>
#include <linux/string.h>

#include <asm/bootargs.h>
#include <asm/devtree.h>
#include <asm/irq.h>
#include <asm/pgtable.h>
#include <asm/processor.h>
#include <asm/sections.h>
#include <asm/setup.h>
#include <asm/thread.h>

static char __initdata command_line[COMMAND_LINE_SIZE];

#ifdef CONFIG_CMDLINE_BOOL
static char __initdata builtin_cmdline[COMMAND_LINE_SIZE] = CONFIG_CMDLINE;
#endif

/*
 * setup_arch()
 *	Setup the architecture dependent portions of the system.
 */
void __init setup_arch(char **cmdline_p)
{
	unsigned long ram_start, ram_end;

	processor_init();
	bootargs_init();
	init_soft_interrupts();

	setup_initial_init_mm(_stext, _etext, _edata, _end);

	processor_dram(&ram_start, &ram_end);
	ram_end &= PAGE_MASK;

	/* The boot loader stores the command line at the end of the RAM. */
	strscpy(boot_command_line, (char *)(ram_end - COMMAND_LINE_SIZE),
		COMMAND_LINE_SIZE);

#ifdef CONFIG_CMDLINE_BOOL
#ifdef CONFIG_CMDLINE_OVERRIDE
	strscpy(boot_command_line, builtin_cmdline, COMMAND_LINE_SIZE);
#else
	if (builtin_cmdline[0]) {
		strlcat(builtin_cmdline, " ", COMMAND_LINE_SIZE);
		strlcat(builtin_cmdline, boot_command_line, COMMAND_LINE_SIZE);
		strscpy(boot_command_line, builtin_cmdline, COMMAND_LINE_SIZE);
	}
#endif
#endif
	strscpy(command_line, boot_command_line, COMMAND_LINE_SIZE);
	*cmdline_p = command_line;

	pr_info("%s Processor, Ubicom, Inc. <www.ubicom.com>\n", CPU);

	if (devtree)
		devtree_print();

	/* The PIC thread needs the kernel stack of each hardware thread. */
	sw_ksp[thread_get_self()] = (unsigned int)current_thread_info();

	/*
	 * The first megabyte belongs to the code that runs on the other
	 * hardware threads.
	 */
	memblock_add(PAGE_OFFSET, ram_end - PAGE_OFFSET);
	memblock_reserve(PAGE_OFFSET, __pa(_end) - PAGE_OFFSET);

	/*
	 * The default of 256 pages is 4 MB with 16K pages.  LinuxThreads places
	 * the thread stacks every 2 MB, use the size of a 4K page machine.
	 */
	stack_guard_gap = SZ_1M;

	parse_early_param();

	init_kernel_page_tables();
	paging_init();

	/* The PIC thread delivers interrupts to this thread. */
	thread_set_mainline(thread_get_self());
}
