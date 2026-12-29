# SPDX-License-Identifier: GPL-2.0
#
# Makefile for the linux kernel.
#

always-$(KBUILD_BUILTIN) := vmlinux.lds

obj-y := head.o head-uc-fr401.o head-uc-fr451.o head-uc-fr555.o \
	 entry.o entry-table.o break.o switch_to.o \
	 process.o traps.o ptrace.o signal.o dma.o \
	 sys_frv.o time.o setup.o syscalltable.o \
	 debug-stub.o irq.o sleep.o

obj-$(CONFIG_GDBSTUB)		+= gdb-stub.o gdb-io.o

obj-$(CONFIG_MB93091_VDK)	+= irq-mb93091.o
obj-$(CONFIG_MB93093_PDK)	+= irq-mb93093.o
obj-$(CONFIG_PM)		+= pm.o cmode.o
ifeq ($(CONFIG_PM),y)
obj-$(CONFIG_MB93093_PDK)	+= pm-mb93093.o
endif
obj-$(CONFIG_FUJITSU_MB93493)	+= irq-mb93493.o
obj-$(CONFIG_SYSCTL)		+= sysctl.o
obj-$(CONFIG_MODULES)		+= module.o frv_ksyms.o
