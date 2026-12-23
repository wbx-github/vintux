# SPDX-License-Identifier: GPL-2.0
#
# arch/cris/boot/Makefile
#

objcopyflags-$(CONFIG_ETRAX_ARCH_V10) += -R .note -R .comment
objcopyflags-$(CONFIG_ETRAX_ARCH_V32) += --remove-section=.bss --remove-section=.note.gnu.build-id

OBJCOPYFLAGS = -O binary $(objcopyflags-y)


subdir- := compressed rescue
targets := Image

$(obj)/Image: vmlinux FORCE
	$(call if_changed,objcopy)
	@echo '  Kernel: $@ is ready'

$(obj)/compressed/vmlinux: $(obj)/Image FORCE
	$(Q)$(MAKE) $(build)=$(obj)/compressed $@
ifdef CONFIG_ETRAX_AXISFLASHMAP
	$(Q)$(MAKE) $(build)=$(obj)/rescue $(obj)/rescue/rescue.bin
endif

# The Image is unpacked to 0x40004000 and must not run into the decompressor,
# which is linked to 0x40700000.
# The decompressor runs at 0x40700000. The Axis NAND boot loader puts the zImage
# at 0x40440000, there the unpacked kernel has to end before that.
max-size-y := 7323648
max-size-$(CONFIG_ETRAX_NANDBOOT) := 4440064

check_size = $(shell stat -c %s $(obj)/Image)

$(obj)/zImage:  $(obj)/compressed/vmlinux
	@if [ $(check_size) -gt $(max-size-y) ]; then \
		echo >&2 "Image is $(check_size) bytes, zImage can only unpack $(max-size-y) bytes"; \
		exit 1; \
	fi
	@cp $< $@
	@echo '  Kernel: $@ is ready'
