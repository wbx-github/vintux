/* SPDX-License-Identifier: GPL-2.0 */
.section .dtb.init.rodata,"a"
.balign 8
.global __dtb_builtin
__dtb_builtin:
.incbin "arch/lm32/boot/dts/system.dtb"
