# SPDX-License-Identifier: GPL-2.0

dtb-$(CONFIG_PLAT_MILKYMIST)	+= milkymist_one.dtb
dtb-$(CONFIG_PLAT_LITEX)	+= litex_atlys.dtb litex_sim.dtb

# system.dtb is the device tree that gets linked into the kernel
BUILTIN_DTB := $(or $(DTB),$(CONFIG_LM32_BUILTIN_DTB_NAME))

obj-y += linked_dtb.o

$(obj)/linked_dtb.o: $(obj)/system.dtb

targets += system.dtb $(BUILTIN_DTB).dtb
$(obj)/system.dtb: $(obj)/$(BUILTIN_DTB).dtb FORCE
	$(call if_changed,copy)
