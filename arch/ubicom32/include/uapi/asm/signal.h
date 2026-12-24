/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef _UAPI_ASM_UBICOM32_SIGNAL_H
#define _UAPI_ASM_UBICOM32_SIGNAL_H

/* sa_restorer is part of the ABI, but the kernel does not use it */
#define SA_RESTORER	0x04000000

#include <asm-generic/signal.h>

#endif
