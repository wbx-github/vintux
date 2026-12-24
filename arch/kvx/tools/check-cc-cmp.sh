#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
#
# Some versions of the kvx compiler turn "a - 1 < b" into "a <= b" even if a and
# b are unsigned, which is wrong if a is 0. All the range checks written that
# way are broken, and the kernel crashes at boot in netlink_has_listeners().
#
# Print "y" if the compiler given as argument is broken.

cat << "END" | "$@" -x c - -c -O2 -S -o - 2>/dev/null | grep -q 'compw\.gtu' && echo y
unsigned int test(unsigned int a, unsigned int *b, unsigned long *bits)
{
	if (a - 1 < *b)
		return (bits[(a - 1) / 64] >> ((a - 1) % 64)) & 1;
	return 0;
}
END
exit 0
