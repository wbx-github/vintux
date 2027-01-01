/* SPDX-License-Identifier: GPL-2.0 */
/* ld script to make Meta Linux kernel */

/*
 * EXIT_TEXT has to be kept until boot, since e.g. the exception table refers to
 * it.
 */
#define RUNTIME_DISCARD_EXIT

#include <asm/thread_info.h>
#include <asm/page.h>
#include <asm/cache.h>

#include <asm-generic/vmlinux.lds.h>

#include "vmlinux-symbols.lds.h"

OUTPUT_FORMAT("elf32-metag", "elf32-metag", "elf32-metag")
OUTPUT_ARCH(metag)
ENTRY(__start)

_jiffies = _jiffies_64;

#ifdef CONFIG_FUNCTION_TRACER
/* FTRACE_WARN() and friends come without the underscore of C symbols. */
ftrace_stub = _ftrace_stub;
arch_ftrace_ops_list_func = _arch_ftrace_ops_list_func;
_ftrace_ops_list_func = _arch_ftrace_ops_list_func;
PROVIDE(_ftrace_stub_graph = _ftrace_stub);
#endif

SECTIONS
{
  . = CONFIG_PAGE_OFFSET;
  _text = .;
  __text = .;
  __stext = .;
  _stext = .;			/* for kallsyms */
  HEAD_TEXT_SECTION
  .text : {
	TEXT_TEXT
	SCHED_TEXT
	LOCK_TEXT
	KPROBES_TEXT
	IRQENTRY_TEXT
	SOFTIRQENTRY_TEXT
	*(.text.*)
	*(.fixup)
	*(.gnu.warning)
	}

  __etext = .;			/* End of text section */
  _etext = .;			/* for kallsyms */

  __sdata = .;
  RO_DATA(PAGE_SIZE)
  RW_DATA(L1_CACHE_BYTES, PAGE_SIZE, THREAD_SIZE)
  __edata = .;			/* End of data section */

  EXCEPTION_TABLE(16)

  . = ALIGN(PAGE_SIZE);		/* Init code and data */
  ___init_begin = .;
  INIT_TEXT_SECTION(PAGE_SIZE)
  .exit.text : {
	EXIT_TEXT
  }
  INIT_DATA_SECTION(16)
  .exit.data : {
	EXIT_DATA
  }

  .init.arch.info : {
	  ___arch_info_begin = .;
	  *(.arch.info.init)
	  ___arch_info_end = .;
  }

  PERCPU_SECTION(L1_CACHE_BYTES)

  ___init_end = .;

  BSS_SECTION(0, PAGE_SIZE, 0)

  __end = .;

  . = ALIGN(PAGE_SIZE);
  __heap_start = .;

  C_SYMBOLS

  STABS_DEBUG
  DWARF_DEBUG
  MODINFO
  ELF_DETAILS

  DISCARDS
}
