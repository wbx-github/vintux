/* SPDX-License-Identifier: GPL-2.0 */
/* ld script to make FRV Linux kernel
 * Written by Martin Mares <mj@atrey.karlin.mff.cuni.cz>;
 */
OUTPUT_FORMAT("elf32-frv", "elf32-frv", "elf32-frv")
OUTPUT_ARCH(frv)
ENTRY(_start)

/* the exception table is unused, but nothing in it needs to be written to */
#define RO_EXCEPTION_TABLE_ALIGN	8

/* the debug mode stack */
#define BSS_FIRST_SECTIONS		*(.bss..stack)

#include <asm-generic/vmlinux.lds.h>
#include <asm/processor.h>
#include <asm/page.h>
#include <asm/cache.h>
#include <asm/thread_info.h>

jiffies = jiffies_64 + 4;

__page_offset = CONFIG_PAGE_OFFSET;	/* start of area covered by struct pages */
__kernel_image_start = __page_offset;	/* address at which kernel image resides */

SECTIONS
{
	. = __kernel_image_start;

	/* discardable initialisation code and data
	 * - head.S has to be the first thing in the image
	 */
	__init_begin = .;

	.head.text : {
		HEAD_TEXT
	}
	INIT_TEXT_SECTION(4)
	.exit.text : {
		EXIT_TEXT
	}
	INIT_DATA_SECTION(8)
	.exit.data : {
		EXIT_DATA
	}
	PERCPU_SECTION(L1_CACHE_BYTES)

	. = ALIGN(PAGE_SIZE);
	__init_end = .;

	.trap : {
		/* trap table management - read entry-table.S before modifying */
		. = ALIGN(8192);
		__trap_tables = .;
		*(.trap.user)
		*(.trap.kernel)
		. = ALIGN(4096);
		*(.trap.break)
	}

	/* Text and read-only data */
	. = ALIGN(4);
	_text = .;
	_stext = .;
	.text : {
		*(.text..start)
		*(.text..entry)
		*(.text..break)
		TEXT_TEXT
		SCHED_TEXT
		LOCK_TEXT
		IRQENTRY_TEXT
		SOFTIRQENTRY_TEXT
		*(.fixup)
		*(.gnu.warning)
	}
	_etext = .;			/* End of text section */

	RO_DATA(PAGE_SIZE)

	.trap.tables : {
		/* the vector table is indexed by TBR.TT */
		*(.trap.vector)

		/* this clause must not be modified - the ordering and adjacency are imperative */
		__trap_fixup_tables = .;
		*(.trap.fixup.user)
		*(.trap.fixup.kernel)
	}

	_sdata = .;
	RW_DATA(L1_CACHE_BYTES, PAGE_SIZE, THREAD_SIZE)

	/* GP section */
	. = ALIGN(L1_CACHE_BYTES);
	_gp = . + 2048;
	PROVIDE (gp = _gp);

	.sdata : {
		*(.sdata .sdata.*)
	}
	_edata = .;			/* End of data section */

	/* BSS
	 * - head.S clears it in chunks of 32 bytes
	 */
	. = ALIGN(L1_CACHE_BYTES);
	BSS_SECTION(L1_CACHE_BYTES, PAGE_SIZE, 32)
	_end = .;
	. = ALIGN(PAGE_SIZE);
	__kernel_image_end = .;

	STABS_DEBUG
	DWARF_DEBUG
	MODINFO
	ELF_DETAILS

	DISCARDS
}

__kernel_image_size_no_bss = __bss_start - __kernel_image_start;
