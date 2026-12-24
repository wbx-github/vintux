# SPDX-License-Identifier: GPL-2.0
always-$(KBUILD_BUILTIN) := vmlinux.lds
CPPFLAGS_vmlinux.lds := -DIP8000 -DUBICOM32_ARCH_VERSION=5

obj-y := head.o devtree.o emulate.o entry_v5.o irq.o os_node.o pic.o process.o \
	 processor.o ptrace.o reboot.o setup.o signal.o stacktrace.o \
	 switch_to.o sys_ubicom32.o syscalltable.o thread.o time.o traps.o \
	 ubicom32_ksyms.o ubicom32_syscall.o unaligned_trap.o
obj-$(CONFIG_MODULES) += module.o
