# SPDX-License-Identifier: GPL-2.0

always-$(KBUILD_BUILTIN) += vmlinux.lds

obj-y += head.o
obj-y += entry.o irq.o process.o ptrace.o setup.o signal.o syscall_table.o
obj-y += time.o traps.o

obj-$(CONFIG_MODULES)			+= module.o
obj-$(CONFIG_LM32_MILKYMIST_TIMER)	+= time-milkymist.o
obj-$(CONFIG_LM32_LITEX_TIMER)		+= time-litex.o
