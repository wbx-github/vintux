/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * arch/ubicom32/kernel/vmlinux.lds.S
 *	Linker script of the kernel
 *
 * The boot loader copies the image to KERNELSTART and jumps to its first
 * instruction.  head.S copies the .syscall_text, .ocm_text and .ocm_data
 * sections to the on-chip memory (OCM).  Parts of the OCM belong to the code
 * that runs on the other hardware threads, see asm/ocm_size.h.
 */
#define __LINKER__
#define LOAD_OFFSET 0

#include <asm/page.h>
#include <asm-generic/vmlinux.lds.h>
#include <asm/cache.h>
#include <asm/mmu_hardware.h>
#include <asm/mmu_ptec.h>
#include <asm/ocm_size.h>
#include <asm/thread_info.h>
#include <asm/ubicom32.h>

#define OCM_FREE_START	(OCMSTART + APP_OCM_CODE_SIZE)
#define OCM_FREE_END	(OCMEND - APP_OCM_DATA_SIZE)

OUTPUT_ARCH(ubicom32)
ENTRY(__skip_syscall_section)

jiffies = jiffies_64 + 4;

/* Fixed locations for gdb and for the processor node. */
__ocm_begin		= OCMSTART;
__ocm_limit		= __ocm_begin + OCMSIZE;
__sdram_begin		= SDRAMSTART;
__sdram_limit		= __sdram_begin + CONFIG_MIN_RAMSIZE;
__filemedia_begin_addr	= FLASHSTART;
__filemedia_end_addr	= __filemedia_begin_addr + 0x00800000;
__os_syscall_begin	= OS_SYSCALL_BEGIN;
__os_syscall_end	= OS_SYSCALL_END;

SECTIONS
{
	. = KERNELSTART;
	_begin = .;

	.fixed_text : AT(ADDR(.fixed_text)) {
		KEEP(*(.skip_syscall))
		. = ALIGN(16);
	}

	/* System call entry, the address is known to the processor node. */
	__syscall_text_load_begin = .;
	.syscall_text OS_SYSCALL_BEGIN : AT(__syscall_text_load_begin) {
		__syscall_text_run_begin = .;
		KEEP(*(.syscall_entry.text))
		. = ALIGN(4);
		__syscall_text_run_end = .;
	}
	. = __syscall_text_load_begin + SIZEOF(.syscall_text);

	__ocm_text_load_begin = .;
	.ocm_text OCM_FREE_START : AT(__ocm_text_load_begin) {
		__ocm_text_run_begin = .;
		*(.ocm_text .ocm_text.*)
		*(.text.tlb .text.tlb_* .text.pic .text.pic_*)
		. = ALIGN(4);
		__ocm_text_run_end = .;
	}
	/* A sector can hold either code or data. */
	__data_begin = ALIGN(__ocm_text_run_end, OCM_SECTOR_SIZE);
	. = __ocm_text_load_begin + SIZEOF(.ocm_text);

	__ocm_data_load_begin = .;
	.ocm_data __data_begin : AT(__ocm_data_load_begin) {
		__ocm_data_run_begin = .;
		/*
		 * The entries of the page table cache come first, the hardware
		 * needs them aligned to their size.
		 */
		. = ALIGN(TLB_PTEC_ENTRIES_PER_WAY * 4 * 2);
		*(.ptec_entries)
		*(.ptec_tags)
		*(.ocm_data)
		. = ALIGN(4);
		__ocm_data_run_end = .;
	}
	__ocm_free_begin = __ocm_data_run_end;
	__ocm_free_end = OCM_FREE_END;
	. = __ocm_data_load_begin + SIZEOF(.ocm_data);

	. = ALIGN(16);
	.text : AT(ADDR(.text)) {
		_text = .;
		_stext = .;
		HEAD_TEXT
		TEXT_TEXT
		SCHED_TEXT
		LOCK_TEXT
		KPROBES_TEXT
		IRQENTRY_TEXT
		SOFTIRQENTRY_TEXT
		*(.text.*)
		*(.fixup)
		. = ALIGN(4);
		_etext = .;
	}

	EXCEPTION_TABLE(16)

	_sdata = .;
	RO_DATA(PAGE_SIZE)
	RW_DATA(L1_CACHE_BYTES, PAGE_SIZE, THREAD_SIZE)
	_edata = .;
	_data_protection_end = .;

	. = ALIGN(PAGE_SIZE);
	__init_begin = .;
	INIT_TEXT_SECTION(PAGE_SIZE)
	INIT_DATA_SECTION(16)
	.exit.text : AT(ADDR(.exit.text)) { EXIT_TEXT }
	.exit.data : AT(ADDR(.exit.data)) { EXIT_DATA }
	PERCPU_SECTION(L1_CACHE_BYTES)
	. = ALIGN(PAGE_SIZE);
	__init_end = .;

	BSS_SECTION(0, PAGE_SIZE, 4)
	_sbss = __bss_start;
	_ebss = __bss_stop;
	_end = .;

	STABS_DEBUG
	DWARF_DEBUG
	MODINFO
	ELF_DETAILS

	DISCARDS
}

ASSERT(__syscall_text_run_end <= OS_SYSCALL_END, "system call entry is too large")
ASSERT(__ocm_data_run_end <= OCM_FREE_END, "OCM is full")
