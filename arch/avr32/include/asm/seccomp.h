/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __ASM_AVR32_SECCOMP_H
#define __ASM_AVR32_SECCOMP_H

#include <asm/unistd.h>

#include <asm-generic/seccomp.h>

#define SECCOMP_ARCH_NATIVE		AUDIT_ARCH_AVR32
#define SECCOMP_ARCH_NATIVE_NR		NR_syscalls
#define SECCOMP_ARCH_NATIVE_NAME	"avr32"

#endif /* __ASM_AVR32_SECCOMP_H */
