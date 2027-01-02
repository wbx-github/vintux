# SPDX-License-Identifier: GPL-2.0
#
#  Copyright (C) 2001,02,03,05  NEC Corporation
#  Copyright (C) 2001,02,03,05  Miles Bader <miles@gnu.org>
#

KBUILD_DEFCONFIG := sim_defconfig

ifeq ($(CROSS_COMPILE),)
CROSS_COMPILE := $(call cc-cross-prefix, v850-linux- v850-openadk-linux-uclibc-)
endif

cflags-$(CONFIG_V850E)	:= -mv850e

# The toolchain puts an underscore in front of C symbols, do not do that here.
KBUILD_CFLAGS += $(cflags-y) -fno-leading-underscore
KBUILD_AFLAGS += $(cflags-y)
# r16 is a fixed pointer to the current task
KBUILD_CFLAGS += -ffixed-r16 -mno-prolog-function
KBUILD_CFLAGS += -DUTS_SYSNAME=\"uClinux\"

# jarl only reaches +/- 2 MB, the kernel is larger
KBUILD_CFLAGS += -mlong-calls

libs-y	+= arch/v850/lib/

all: vmlinux
