/* SPDX-License-Identifier: GPL-2.0 */
/*
 * kernel linker script for v850 platforms
 *
 *  Copyright (C) 2001,02,03  NEC Electronics Corporation
 *  Copyright (C) 2001,02,03  Miles Bader <miles@gnu.org>
 */

#define RO_EXCEPTION_TABLE_ALIGN	16

#include <asm-generic/vmlinux.lds.h>
#include <asm/cache.h>
#include <asm/machdep.h>
#include <asm/page.h>
#include <asm/thread_info.h>

ENTRY(_start)
jiffies = jiffies_64;

SECTIONS
{
	/* the CPU expects the interrupt vectors here */
	. = 0;
	.intv : {
		KEEP(*(.intv))
	}

	. = RAM_ADDR;
	_text = .;
	HEAD_TEXT_SECTION
	.text : {
		_stext = .;
		TEXT_TEXT
		SCHED_TEXT
		LOCK_TEXT
		IRQENTRY_TEXT
		SOFTIRQENTRY_TEXT
		_etext = .;
	}

	_sdata = .;
	RO_DATA(PAGE_SIZE)
	RW_DATA(L1_CACHE_BYTES, PAGE_SIZE, THREAD_SIZE)
	_edata = .;

	. = ALIGN(PAGE_SIZE);
	__init_begin = .;
	INIT_TEXT_SECTION(PAGE_SIZE)
	INIT_DATA_SECTION(16)
	PERCPU_SECTION(L1_CACHE_BYTES)
	. = ALIGN(PAGE_SIZE);
	__init_end = .;

	BSS_SECTION(4, PAGE_SIZE, 4)
	_end = .;

	STABS_DEBUG
	DWARF_DEBUG
	MODINFO
	ELF_DETAILS
	DISCARDS
}
