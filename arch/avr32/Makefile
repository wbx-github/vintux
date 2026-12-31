# SPDX-License-Identifier: GPL-2.0-only
#
# This file is included by the global makefile so that you can add your own
# architecture-specific flags and dependencies.
#
# Copyright (C) 2004-2006 Atmel Corporation.

# Default target when executing plain make
.PHONY: all
all: uImage

KBUILD_DEFCONFIG	:= atngw100_defconfig

KBUILD_CFLAGS	+= -pipe -mno-pic -D__linux__
KBUILD_AFLAGS	+= -mrelax -mno-pic
KBUILD_CFLAGS_MODULE += -mno-relax
KBUILD_AFLAGS_MODULE += -mno-relax
LDFLAGS_vmlinux	+= --relax

cpuflags-$(CONFIG_PLATFORM_AT32AP)	+= -march=ap

KBUILD_CFLAGS	+= $(cpuflags-y)
KBUILD_AFLAGS	+= $(cpuflags-y)

CHECKFLAGS	+= -D__avr32__ -D__BIG_ENDIAN

libs-y					+= arch/avr32/lib/

BOOT_TARGETS := vmlinux.bin uImage uImage.srec

.PHONY: $(BOOT_TARGETS)

boot := arch/$(ARCH)/boot/images

KBUILD_IMAGE := $(boot)/uImage

$(BOOT_TARGETS): vmlinux
	$(Q)$(MAKE) $(build)=$(boot) $(boot)/$@

define archhelp
  echo '* uImage		- Create a bootable image for U-Boot'
  echo '  vmlinux.bin		- Uncompressed raw image'
endef
