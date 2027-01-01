# SPDX-License-Identifier: GPL-2.0
#
# Makefile for bootable kernel images
#

targets := vmlinux.bin uboot-stub.o uboot-stub.bin uImage

OBJCOPYFLAGS_vmlinux.bin := -O binary
$(obj)/vmlinux.bin: vmlinux FORCE
	$(call if_changed,objcopy)

# The U-Boot of the InMys C6745 module only accepts images for ARM. The load
# address is the position behind the image header when the uImage is loaded to
# 0xc1000000, so that bootm starts it in place, see uboot-stub.S.
UIMAGE_ARCH	:= arm
UIMAGE_LOADADDR	:= 0xc1000040

$(obj)/uboot-stub.o: $(obj)/vmlinux.bin

OBJCOPYFLAGS_uboot-stub.bin := -O binary -j .text
$(obj)/uboot-stub.bin: $(obj)/uboot-stub.o FORCE
	$(call if_changed,objcopy)

$(obj)/uImage: $(obj)/uboot-stub.bin FORCE
	$(call if_changed,uimage)
