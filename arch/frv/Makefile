# SPDX-License-Identifier: GPL-2.0-or-later
#
# frv/Makefile
#
# Copyright (c) 2003, 2004 Red Hat Inc.
# - Written by David Howells <dhowells@redhat.com>
# - Derived from arch/m68knommu/Makefile,
#	Copyright (c) 1999,2001  D. Jeff Dionne <jeff@lineo.ca>,
#	Rt-Control Inc. / Lineo, Inc.
#
# Copyright (C) 1998,1999  D. Jeff Dionne <jeff@uclinux.org>,
#                          Kenneth Albanowski <kjahds@kjahds.com>,
#
# Based on arch/m68k/Makefile:
# Copyright (C) 1994 by Hamish Macdonald
#

KBUILD_DEFCONFIG := mb93091_defconfig

ifeq ($(CROSS_COMPILE),)
CROSS_COMPILE := $(call cc-cross-prefix, frv-linux- frv-uclinux- frv-elf-)
endif

KBUILD_CFLAGS	+= -DUTS_SYSNAME=\"uClinux\"

KBUILD_AFLAGS_MODULE += -G0 -mlong-calls
KBUILD_CFLAGS_MODULE += -G0 -mlong-calls

# no small data area, as generic code no longer cares to tell the compiler when a
# variable is in some other section
cflags-y	+= -G0

ifndef CONFIG_FRAME_POINTER
cflags-y	+= -mno-linked-fp
endif

cpuflags-y				:= -mcpu=fr400
cpuflags-$(CONFIG_CPU_FR451_COMPILE)	:= -mcpu=fr450
cpuflags-$(CONFIG_CPU_FR551_COMPILE)	:= -mcpu=fr550

# pretend the kernel is going to run on an FR400 with no media-fp unit
# - reserve CC3 for use with atomic ops
# - all the extra registers are dealt with only at context switch time
KBUILD_CFLAGS	+= $(cflags-y) $(cpuflags-y)
KBUILD_CFLAGS	+= -mno-fdpic -mgpr-32 -msoft-float -mno-media
KBUILD_CFLAGS	+= -ffixed-fcc3 -ffixed-cc3 -ffixed-gr15 -ffixed-icc2
KBUILD_AFLAGS	+= $(cpuflags-y) -mno-fdpic

libs-y		+= arch/frv/lib/

boot := arch/frv/boot

all: Image

Image: vmlinux
	$(Q)$(MAKE) $(build)=$(boot) $(boot)/$@

define archhelp
  echo  '* Image        - Uncompressed kernel image (arch/frv/boot/Image)'
endef
