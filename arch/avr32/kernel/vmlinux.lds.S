/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * AVR32 linker script for the Linux kernel
 *
 * Copyright (C) 2004-2006 Atmel Corporation
 */
#include <asm-generic/vmlinux.lds.h>
#include <asm/cache.h>
#include <asm/page.h>
#include <asm/thread_info.h>

OUTPUT_FORMAT("elf32-avr32", "elf32-avr32", "elf32-avr32")
OUTPUT_ARCH(avr32)
ENTRY(_start)

/* Big endian */
jiffies = jiffies_64 + 4;

SECTIONS
{
	. = CONFIG_ENTRY_ADDRESS;
	/* the linker can't relax references to symbols outside of a section */
	.head.text : AT(ADDR(.head.text) - LOAD_OFFSET) {
		_text = .;
		__init_begin = .;
		HEAD_TEXT
	}
	.init.text : {
		_sinittext = .;
		INIT_TEXT
		/*
		 * .exit.text is discarded at runtime, not link time, to deal
		 * with references from __bug_table
		 */
		EXIT_TEXT
		_einittext = .;
	}
	INIT_DATA_SECTION(16)
	PERCPU_SECTION(L1_CACHE_BYTES)
	. = ALIGN(PAGE_SIZE);
	__init_end = .;

	.text : {
		_evba = .;
		_stext = .;
		*(.ex.text)
		*(.irq.text)
		IRQENTRY_TEXT
		SOFTIRQENTRY_TEXT
		KPROBES_TEXT
		TEXT_TEXT
		SCHED_TEXT
		LOCK_TEXT
		*(.fixup)
		*(.gnu.warning)
		_etext = .;
	} = 0xd703d703

	RO_DATA(PAGE_SIZE)

	_sdata = .;
	RW_DATA(L1_CACHE_BYTES, PAGE_SIZE, THREAD_SIZE)
	EXCEPTION_TABLE(4)
	_edata = .;

	BSS_SECTION(8, 8, 8)
	_end = .;

	STABS_DEBUG
	DWARF_DEBUG
	MODINFO
	ELF_DETAILS

	DISCARDS
}
