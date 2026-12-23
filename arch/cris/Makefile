# SPDX-License-Identifier: GPL-2.0
#
# arch/cris/Makefile
#
# This file is included by the global makefile so that you can add your own
# architecture-specific flags and dependencies.

KBUILD_DEFCONFIG := etraxfs_defconfig

arch-y := v10
arch-$(CONFIG_ETRAX_ARCH_V10) := v10
arch-$(CONFIG_ETRAX_ARCH_V32) := v32

SARCH := arch-$(arch-y)
inc := -I$(srctree)/arch/cris/include/uapi/$(SARCH)
inc += -I$(srctree)/arch/cris/include/$(SARCH)
inc += -I$(srctree)/arch/cris/include/uapi/$(SARCH)/arch
inc += -I$(srctree)/arch/cris/include/$(SARCH)/arch
ifdef CONFIG_ETRAXFS
inc += -I$(srctree)/arch/cris/include/$(SARCH)/mach-fs
inc += -I$(srctree)/arch/cris/include/$(SARCH)/mach-fs/mach
endif

KBUILD_LDFLAGS	+= -m crislinux

OBJCOPYFLAGS	:= -O binary -R .note -R .comment -S

KBUILD_AFLAGS	+= -mlinux -march=$(arch-y)
KBUILD_CFLAGS	+= -mlinux -march=$(arch-y) -pipe
# struct members are byte aligned anyway, gcc complains about each __packed
KBUILD_CFLAGS	+= -Wno-attributes
KBUILD_CPPFLAGS	+= $(inc)

ifdef CONFIG_FRAME_POINTER
KBUILD_CFLAGS	+= -fno-omit-frame-pointer
endif

LIBGCC		:= $(shell $(CC) $(KBUILD_CFLAGS) -print-libgcc-file-name)

# The flash drivers here need the chip drivers in drivers/mtd to be initialized
# first, so link this after them.
drivers-$(CONFIG_ETRAX_ARCH_V10) += arch/cris/arch-v10/drivers/
drivers-$(CONFIG_ETRAX_ARCH_V32) += arch/cris/arch-v32/drivers/

libs-y		+= arch/cris/$(SARCH)/lib/ $(LIBGCC)

boot := arch/cris/boot

all: zImage

zImage Image: vmlinux
	$(Q)$(MAKE) $(build)=$(boot) $(boot)/$@

CLEAN_FILES += \
	$(boot)/zImage \
	$(boot)/compressed/decompress.bin \
	$(boot)/compressed/piggy.gz \
	$(boot)/rescue/rescue.bin

define archhelp
  echo  '* zImage        - Compressed kernel image (arch/cris/boot/zImage)'
  echo  '  Image         - Uncompressed kernel image (arch/cris/boot/Image)'
endef
