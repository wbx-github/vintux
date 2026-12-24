// SPDX-License-Identifier: GPL-2.0
/*
 * The functions of libgcc for signed division.  The CPU can only divide
 * unsigned numbers; the kernel needs one with the divider anyway.
 */

#include <linux/export.h>

int __divsi3(int a, int b);
int __modsi3(int a, int b);

int __divsi3(int a, int b)
{
	unsigned int ua = a < 0 ? -(unsigned int)a : a;
	unsigned int ub = b < 0 ? -(unsigned int)b : b;
	unsigned int res = ua / ub;

	return (a ^ b) < 0 ? -res : res;
}
EXPORT_SYMBOL(__divsi3);

int __modsi3(int a, int b)
{
	unsigned int ua = a < 0 ? -(unsigned int)a : a;
	unsigned int ub = b < 0 ? -(unsigned int)b : b;
	unsigned int res = ua % ub;

	return a < 0 ? -res : res;
}
EXPORT_SYMBOL(__modsi3);
