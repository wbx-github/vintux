# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2017-2023 Kalray Inc.

ifeq ($(CROSS_COMPILE),)
CROSS_COMPILE := kvx-elf-
endif

KBUILD_DEFCONFIG := default_defconfig

LDFLAGS_vmlinux := -X
OBJCOPYFLAGS := -O binary -R .comment -R .note -R .bootloader -S

kvx-march-$(CONFIG_KVX_SUBARCH_KV3_1) := -march=kv3-1
kvx-march-$(CONFIG_KVX_SUBARCH_KV3_2) := -march=kv3-2

DEFAULT_OPTS := -nostdlib -fno-builtin $(kvx-march-y)
KBUILD_CFLAGS += $(DEFAULT_OPTS)
KBUILD_AFLAGS += $(DEFAULT_OPTS)
KBUILD_CFLAGS_MODULE += -mfarcall

KBUILD_LDFLAGS += -m elf64kvx

libs-y += arch/kvx/lib/

# The division routines of arch/kvx/lib need a recent compiler
ifneq ($(CONFIG_CC_HAS_KVX_VECTOR_BUILTINS),y)
libs-y += $(shell $(CC) $(KBUILD_CFLAGS) -print-libgcc-file-name)
endif

archprepare: checkcc

PHONY += checkcc
checkcc:
ifeq ($(shell $(CONFIG_SHELL) $(srctree)/arch/kvx/tools/check-cc-cmp.sh $(CC)),y)
	@echo '*** $(CC) miscompiles unsigned comparisons ("a - 1 < b" with a == 0).' >&2
	@echo '*** The resulting kernel would not boot. Please fix the *comp_<code>_incr' >&2
	@echo '*** and *comp_<code>_decr patterns of gcc/config/kvx/kvx.md.' >&2
	@false
endif
