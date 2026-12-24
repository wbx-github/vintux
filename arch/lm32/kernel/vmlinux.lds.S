/* SPDX-License-Identifier: GPL-2.0 */
#include <asm/page.h>
#include <asm-generic/vmlinux.lds.h>
#include <asm/cache.h>
#include <asm/thread_info.h>

OUTPUT_FORMAT("elf32-lm32")
OUTPUT_ARCH(lm32)
ENTRY(_start)

jiffies = jiffies_64 + 4;

SECTIONS
{
	. = CONFIG_KERNEL_BASE_ADDR;

	_text = .;
	_stext = .;
	HEAD_TEXT_SECTION
	.text : {
		. = ALIGN(512);
		*(.exception.text)
		TEXT_TEXT
		SCHED_TEXT
		LOCK_TEXT
		KPROBES_TEXT
		IRQENTRY_TEXT
		SOFTIRQENTRY_TEXT
		*(.fixup)
		*(.gnu.warning)
	}
	_etext = .;

	_sdata = .;
	RO_DATA(PAGE_SIZE)

	. = ALIGN(PAGE_SIZE);
	__init_begin = .;
	INIT_TEXT_SECTION(PAGE_SIZE)
	INIT_DATA_SECTION(16)
	PERCPU_SECTION(L1_CACHE_BYTES)
	__init_end = .;

	RW_DATA(L1_CACHE_BYTES, PAGE_SIZE, THREAD_SIZE)
	_edata = .;

	EXCEPTION_TABLE(16)

	BSS_SECTION(4, 4, 4)
	_end = .;

	ASSERT((exception_vectors & 511) == 0, "exception_vectors is not aligned")

	STABS_DEBUG
	DWARF_DEBUG
	MODINFO
	ELF_DETAILS

	DISCARDS
}
