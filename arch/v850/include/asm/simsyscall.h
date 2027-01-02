/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_V850_SIMSYSCALL_H
#define _ASM_V850_SIMSYSCALL_H

/*
 * Making system calls to the GDB V850E simulator
 *
 *  Copyright (C) 2001,02  NEC Corporation
 *  Copyright (C) 2001,02  Miles Bader <miles@gnu.org>
 */

#define V850_SIM_SYS_exit		1
#define V850_SIM_SYS_read		3
#define V850_SIM_SYS_write		4
#define V850_SIM_SYS_poll		24
#define V850_SIM_SYS_gettimeofday	116
#define V850_SIM_SYS_make_raw		1024

static inline long v850_sim_syscall(long nr, long a0, long a1, long a2)
{
	register long call __asm__("r6") = nr;
	register long arg0 __asm__("r7") = a0;
	register long arg1 __asm__("r8") = a1;
	register long arg2 __asm__("r9") = a2;
	register long rval __asm__("r10");

	__asm__ __volatile__("trap 31"
			     : "=r" (rval)
			     : "r" (call), "r" (arg0), "r" (arg1), "r" (arg2)
			     : "r11", "cc", "memory");
	return rval;
}

#define V850_SIM_SYSCALL(call, a0, a1, a2)				\
	v850_sim_syscall(V850_SIM_SYS_##call, (long)(a0), (long)(a1),	\
			 (long)(a2))

#endif /* _ASM_V850_SIMSYSCALL_H */
