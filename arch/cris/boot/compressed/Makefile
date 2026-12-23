# SPDX-License-Identifier: GPL-2.0
#
# arch/cris/boot/compressed/Makefile
#

arch-$(CONFIG_ETRAX_ARCH_V10) := v10
arch-$(CONFIG_ETRAX_ARCH_V32) := v32

# keep gcc from turning memset() and memcpy() into calls to themselves
CFLAGS_misc.o += -fno-tree-loop-distribute-patterns
CFLAGS_misc.o += $(if $(CONFIG_KERNEL_XZ),-fno-builtin)

ldflags-y += -T $(src)/decompress_$(arch-y).lds

OBJECTS-$(CONFIG_ETRAX_ARCH_V32) = $(obj)/head_v32.o
OBJECTS-$(CONFIG_ETRAX_ARCH_V10) = $(obj)/head_v10.o
OBJECTS= $(OBJECTS-y) $(obj)/misc.o
OBJCOPYFLAGS = -O binary --remove-section=.bss

suffix-$(CONFIG_KERNEL_GZIP) := gz
suffix-$(CONFIG_KERNEL_XZ) := xz

quiet_cmd_image = BUILD   $@
cmd_image = cat $(obj)/decompress.bin $(obj)/piggy.$(suffix-y) > $@

targets := vmlinux piggy.gz piggy.xz decompress.o decompress.bin \
	head_v10.o head_v32.o misc.o

$(obj)/decompress.o: $(OBJECTS) FORCE
	$(call if_changed,ld)

$(obj)/decompress.bin: $(obj)/decompress.o FORCE
	$(call if_changed,objcopy)

$(obj)/vmlinux: $(obj)/piggy.$(suffix-y) $(obj)/decompress.bin FORCE
	$(call if_changed,image)

$(obj)/piggy.gz: $(obj)/../Image FORCE
	$(call if_changed,gzip)

$(obj)/piggy.xz: $(obj)/../Image FORCE
	$(call if_changed,xzkern)
