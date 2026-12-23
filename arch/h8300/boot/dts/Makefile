# SPDX-License-Identifier: GPL-2.0
dtb-$(CONFIG_H8300H_SIM) += h8300h_sim.dtb
dtb-$(CONFIG_H8S_SIM) += h8s_sim.dtb
dtb-$(CONFIG_H8S_EDOSK2674) += edosk2674.dtb edosk2674-virtio.dtb

# a device tree of the user's own
builtin-dtb := $(addsuffix .dtb,$(CONFIG_BUILTIN_DTB_NAME))
dtb-y := $(sort $(dtb-y) $(builtin-dtb))
