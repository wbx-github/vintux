# SPDX-License-Identifier: GPL-2.0
lib-y := checksum.o delay.o memoryops.o divmod.o libgcc64.o

# The assembler code of these functions sets the return value.
CFLAGS_divmod.o += -Wno-return-type
