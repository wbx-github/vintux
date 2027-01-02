# SPDX-License-Identifier: GPL-2.0

always-$(KBUILD_BUILTIN) := vmlinux.lds

obj-y := head.o intv.o entry.o irq.o process.o ptrace.o setup.o signal.o \
	 syscalls.o time.o traps.o

obj-$(CONFIG_MODULES) += module.o
obj-$(CONFIG_V850E_SIM) += sim.o simcons.o
