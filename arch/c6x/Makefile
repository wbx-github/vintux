#
# linux/arch/c6x/Makefile
#
# This file is subject to the terms and conditions of the GNU General Public
# License.  See the file "COPYING" in the main directory of this archive
# for more details.
#

KBUILD_DEFCONFIG := dsk6455_defconfig

march-y				:= c64x+
march-$(CONFIG_SOC_TMS320C6678)	:= c674x
march-$(CONFIG_SOC_TMS320C6745)	:= c674x

cflags-y += -march=$(march-y) -mno-dsbt -msdata=none -D__linux__

cflags-$(CONFIG_C6X_BIG_KERNEL) += -mlong-calls

KBUILD_CFLAGS_MODULE   += -mlong-calls -mno-dsbt -msdata=none

KBUILD_CFLAGS   += $(cflags-y)
KBUILD_AFLAGS   += $(cflags-y)

ifdef CONFIG_CPU_BIG_ENDIAN
KBUILD_CFLAGS   += -mbig-endian
KBUILD_AFLAGS   += -mbig-endian
LINKFLAGS       += -mbig-endian
KBUILD_LDFLAGS  += -mbig-endian -EB
CHECKFLAGS	+= -D_BIG_ENDIAN
endif

libs-y          += arch/c6x/lib/

# Default to vmlinux.bin, override when needed
all: vmlinux.bin

boot := arch/c6x/boot

vmlinux.bin: vmlinux
	$(Q)$(MAKE) $(build)=$(boot) $(boot)/$@

ifdef CONFIG_C6X_UBOOT_BOOTARGS
PHONY += uImage
uImage: vmlinux
	$(Q)$(MAKE) $(build)=$(boot) $(boot)/$@
endif

define archhelp
  echo '* vmlinux.bin     - Binary kernel image (arch/$(ARCH)/boot/vmlinux.bin)'
  echo '  uImage          - U-Boot image for the InMys C6745 module (arch/$(ARCH)/boot/uImage),'
  echo '                    has to be loaded to 0xc1000000'
endef
