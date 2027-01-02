/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef _UAPI_ASM_V850_IPCBUF_H
#define _UAPI_ASM_V850_IPCBUF_H

#include <linux/posix_types.h>

/*
 * Note the extra padding, this structure is passed back and forth between
 * kernel and user space. It is not the generic one, __pad1 is in front of seq.
 */
struct ipc64_perm {
	__kernel_key_t		key;
	__kernel_uid32_t	uid;
	__kernel_gid32_t	gid;
	__kernel_uid32_t	cuid;
	__kernel_gid32_t	cgid;
	__kernel_mode_t		mode;
	unsigned short		__pad1;
	unsigned short		seq;
	unsigned short		__pad2;
	unsigned long		__unused1;
	unsigned long		__unused2;
};

#endif /* _UAPI_ASM_V850_IPCBUF_H */
