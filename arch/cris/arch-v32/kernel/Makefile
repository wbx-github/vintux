# SPDX-License-Identifier: GPL-2.0
#
# Makefile for the linux kernel.
#



obj-y   := head.o entry.o irq.o debugport.o \
	   process.o ptrace.o setup.o signal.o traps.o time.o \
	   cache.o cacheflush.o

obj-$(CONFIG_ETRAX_FAST_TIMER) += fasttimer.o
obj-$(CONFIG_MODULES)    += crisksyms.o


