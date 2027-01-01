# SPDX-License-Identifier: GPL-2.0
#
# Makefile for the linux Meta-specific parts of the memory manager.
#

obj-y				+= cache.o
obj-y				+= dma.o
obj-y				+= extable.o
obj-y				+= fault.o
obj-y				+= init.o
obj-y				+= ioremap.o

mmu-y				:= mmu-meta1.o
mmu-$(CONFIG_METAG_META21_MMU)	:= mmu-meta2.o
obj-y				+= $(mmu-y)

obj-$(CONFIG_METAG_L2C)		+= l2cache.o
