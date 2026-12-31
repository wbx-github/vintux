/* SPDX-License-Identifier: GPL-2.0 */
#include <linux/types.h>
#include <linux/uaccess.h>
#include <asm/checksum.h>
#include <asm/page.h>
#include <asm-generic/asm-prototypes.h>

unsigned long long __avr32_lsl64(unsigned long long u, unsigned long b);
unsigned long long __avr32_lsr64(unsigned long long u, unsigned long b);
unsigned long long __avr32_asr64(unsigned long long u, unsigned long b);
