# SPDX-License-Identifier: GPL-2.0
#
# (C) Copyright 2007, Theobroma Systems <www.theobroma-systems.com>

KBUILD_DEFCONFIG := milkymist_defconfig

cflags-y := -mmultiply-enabled -mdivide-enabled \
	    -mbarrel-shift-enabled -msign-extend-enabled

KBUILD_AFLAGS	+= $(cflags-y)
# no gp relative small data: gp belongs to user space
KBUILD_CFLAGS	+= $(cflags-y) -G 0

libs-y		+= arch/lm32/lib/

boot := arch/lm32/boot

# Are we making a simpleImage.<boardname> target? If so, crack out the boardname
DTB := $(subst simpleImage.,,$(filter simpleImage.%, $(MAKECMDGOALS)))
export DTB

all: vmlinux.bin

PHONY += vmlinux.bin
vmlinux.bin: vmlinux
	$(Q)$(MAKE) $(build)=$(boot) $(boot)/$@

ifneq ($(DTB),)
PHONY += simpleImage.$(DTB)
simpleImage.$(DTB): vmlinux
	$(Q)$(MAKE) $(build)=$(boot) $(boot)/$@
endif

define archhelp
  echo '* vmlinux.bin      - Raw binary image, with the CONFIG_LM32_BUILTIN_DTB_NAME'
  echo '                     device tree linked in'
  echo '  simpleImage.<dt> - Raw binary image with <dt>.dtb linked in, for a <dt>.dts'
  echo '                     in arch/lm32/boot/dts/'
endef

MRPROPER_FILES += $(boot)/simpleImage.*
