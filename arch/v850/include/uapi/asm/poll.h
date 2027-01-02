/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef _UAPI_ASM_V850_POLL_H
#define _UAPI_ASM_V850_POLL_H

#define POLLWRNORM	POLLOUT
#define POLLWRBAND	(__force __poll_t)0x0100

#include <asm-generic/poll.h>

#endif /* _UAPI_ASM_V850_POLL_H */
