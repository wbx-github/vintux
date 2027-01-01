# SPDX-License-Identifier: GPL-2.0
dtb-y	+= skeleton.dtb
dtb-y	+= tz1090_generic.dtb

# a device tree of the user's own
builtin-dtb	:= $(addsuffix .dtb,$(CONFIG_BUILTIN_DTB_NAME))
dtb-y		:= $(sort $(dtb-y) $(builtin-dtb))
