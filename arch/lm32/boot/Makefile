# SPDX-License-Identifier: GPL-2.0

targets := vmlinux.bin simpleImage.*

OBJCOPYFLAGS := -O binary -R .note -R .note.gnu.build-id -R .comment -S

$(obj)/vmlinux.bin: vmlinux FORCE
	$(call if_changed,objcopy)

$(obj)/simpleImage.$(DTB): vmlinux FORCE
	$(call if_changed,objcopy)
