# SPDX-License-Identifier: GPL-2.0

ifeq ($(CROSS_COMPILE),)
CROSS_COMPILE := ubicom32-elf-
endif

KBUILD_DEFCONFIG := n900c_defconfig

cflags-y := -march=ubicom32v5 -DIP8000 -DUBICOM32_ARCH_VERSION=5
cflags-y += -mno-fdpic

KBUILD_CFLAGS	+= $(cflags-y) -ffunction-sections
KBUILD_AFLAGS	+= $(cflags-y)
KBUILD_CPPFLAGS	+= -DIP8000 -DUBICOM32_ARCH_VERSION=5
KBUILD_CFLAGS_KERNEL	+= -mfastcall
# Modules live in vmalloc space, out of reach of a call instruction.
KBUILD_CFLAGS_MODULE	+= -mno-fastcall

ldflags-$(CONFIG_LINKER_RELAXATION)	:= --relax
LDFLAGS_vmlinux := $(ldflags-y)

libs-y += arch/ubicom32/lib/

archheaders:
	$(Q)$(MAKE) $(build)=arch/ubicom32/kernel/syscalls all

archprepare: archheaders

all: vmlinux.bin

vmlinux.bin: vmlinux
	$(Q)$(MAKE) $(build)=arch/ubicom32/boot arch/ubicom32/boot/$@

define archhelp
  echo  '* vmlinux.bin  - Flat binary for the boot loader (arch/ubicom32/boot/vmlinux.bin)'
endef
