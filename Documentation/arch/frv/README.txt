Fujitsu FR-V
============

This port runs uClinux, i.e. Linux without an MMU, on the FR401, FR403, FR405,
FR451 and FR551.  It is what was in arch/frv until Linux 4.17 removed it.

The boards are the MB93091 VDK, with or without the MB93090-MB00 motherboard,
and the MB93093 PDK.  Only the former with an FR401 has seen any testing, on
the mb93091 machine of qemu:

  make ARCH=frv CROSS_COMPILE=frv-openadk-linux-uclibc- mb93091_defconfig
  make ARCH=frv CROSS_COMPILE=frv-openadk-linux-uclibc-
  qemu-system-frv -M mb93091 -nographic -m 256 -kernel vmlinux -initrd rootfs.cpio

qemu has one virtio-mmio slot, which the kernel needs to be told about:

  -append "virtio_mmio.device=0x200@0xfc000000:5 root=/dev/vda"

The old port also supported the MMU of the FR451.  This one doesn't, so there is
no "vmlinux" flavour of the kernel, just the "uClinux" one.

Userspace consists of FDPIC ELF binaries.

  atomic-ops.txt	how the atomic operations of the kernel work
  booting.txt		how to boot, and the kernel command line
  clock.txt		the CPU clock scaling interface
  gdbstub.txt		debugging the kernel via a serial port
  kernel-ABI.txt	registers as used by the kernel
