/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_SEGMENT_H
#define _ASM_UBICOM32_SEGMENT_H

/*
 * Layout of the address space
 *
 * 0x00004000 - 0x9fffffff	user space, mapped by the MMU
 * 0xa0000000 - 0xafffffff	vmalloc space and modules, mapped by the MMU
 * 0xb0000000 - 0xffffffff	flash, I/O, on-chip and external RAM, not mapped
 */
#define UBICOM32_FDPIC_TEXT_START	(PAGE_SIZE)
#define UBICOM32_FDPIC_MAPPED_START	0x70000000
#define UBICOM32_FDPIC_STACK_END	UBICOM32_FDPIC_KERNEL_START
#define UBICOM32_FDPIC_KERNEL_START	0xa0000000
#define UBICOM32_FDPIC_KERNEL_END	UBICOM32_FDPIC_UNMAPPED_START
#define UBICOM32_FDPIC_UNMAPPED_START	0xb0000000

/* Special ASIDs, zero is reserved by the hardware */
#define UBICOM32_ASID_KERNEL		1
#define UBICOM32_ASID_START		2

#endif /* _ASM_UBICOM32_SEGMENT_H */
