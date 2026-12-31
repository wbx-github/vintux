# SPDX-License-Identifier: GPL-2.0-only
#
# Makefile for the Linux/AVR32 kernel.
#

always-$(KBUILD_BUILTIN)	+= vmlinux.lds

obj-y				+= head.o

obj-$(CONFIG_SUBARCH_AVR32B)	+= entry-avr32b.o
obj-y				+= syscall_table.o sys_avr32.o idle.o
obj-y				+= setup.o traps.o ocd.o ptrace.o
obj-y				+= signal.o process.o time.o
obj-y				+= switch_to.o cpu.o
obj-$(CONFIG_MODULES)		+= module.o
obj-$(CONFIG_STACKTRACE)	+= stacktrace.o
