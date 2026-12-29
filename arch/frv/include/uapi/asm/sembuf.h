/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef _ASM_SEMBUF_H
#define _ASM_SEMBUF_H

#include <asm/ipcbuf.h>
#include <asm/posix_types.h>

/*
 * The semid64_ds structure for FR-V architecture.
 * Note extra padding because this structure is passed back and forth
 * between kernel and user space.
 *
 * Pad space is left for:
 * - 2 miscellaneous 32-bit values
 */

struct semid64_ds {
	struct ipc64_perm	sem_perm;	/* permissions .. see ipc.h */
	unsigned long		sem_otime;	/* last semop time */
	unsigned long		sem_otime_high;
	unsigned long		sem_ctime;	/* last change time */
	unsigned long		sem_ctime_high;
	unsigned long		sem_nsems;	/* no. of semaphores in array */
	unsigned long		__unused3;
	unsigned long		__unused4;
};

#endif /* _ASM_SEMBUF_H */

