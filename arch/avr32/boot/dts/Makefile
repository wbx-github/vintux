# SPDX-License-Identifier: GPL-2.0-only
dtb-y += atngw100.dtb atngw100mkii.dtb grasshopper.dtb

# a device tree of the user's own
builtin-dtb := $(addsuffix .dtb,$(CONFIG_BUILTIN_DTB_NAME))
dtb-y := $(sort $(dtb-y) $(builtin-dtb))
