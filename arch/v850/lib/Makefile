# SPDX-License-Identifier: GPL-2.0-only
lib-y	:= memcpy.o memset.o

# do not turn the loops into calls of the functions themselves
CFLAGS_memcpy.o += -ffreestanding -fno-tree-loop-distribute-patterns
CFLAGS_memset.o += -ffreestanding -fno-tree-loop-distribute-patterns
