// SPDX-License-Identifier: GPL-2.0
#include <linux/kernel.h>
#include <linux/syscalls.h>

#include <asm/syscalls.h>

/*
 * The registers of the arguments are the same ones as of a function call with
 * up to five arguments.  The compiler wants to have a 64 bit argument in the
 * register pairs r11/r10 or r9/r8 or completely in the memory, which is not
 * the case for the second one here.
 */
asmlinkage long sys_avr32_fallocate(int fd, int mode, u32 offset_hi,
				    u32 offset_lo, u32 len_hi, u32 len_lo)
{
	return ksys_fallocate(fd, mode, ((u64)offset_hi << 32) | offset_lo,
			      ((u64)len_hi << 32) | len_lo);
}
