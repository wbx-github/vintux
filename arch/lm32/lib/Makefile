# SPDX-License-Identifier: GPL-2.0

# do not turn the loops of memcpy() and memset() into calls of themselves
CFLAGS_memcpy.o := -fno-tree-loop-distribute-patterns
CFLAGS_memset.o := -fno-tree-loop-distribute-patterns

lib-y := arithmetic.o delay.o memcpy.o memset.o
