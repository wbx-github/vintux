# SPDX-License-Identifier: GPL-2.0
#
# Makefile for arch/c6x/kernel/
#

always-$(KBUILD_BUILTIN) := vmlinux.lds

obj-y := head.o
obj-y += process.o traps.o irq.o signal.o ptrace.o
obj-y += setup.o sys_c6x.o time.o devicetree.o
obj-y += switch_to.o entry.o vectors.o c6x_ksyms.o
obj-y += soc.o

obj-$(CONFIG_MODULES)           += module.o
