; SPDX-License-Identifier: GPL-2.0-only
;
; Start the kernel from the U-Boot of the InMys C6745 module.
;
; This U-Boot runs from the end of the RAM, but it leaves its stack and its
; global data in the first 2 MB. bootm cannot copy a kernel there without
; overwriting its own stack. So U-Boot starts this code where the image was
; loaded, and the kernel is copied from here, when U-Boot is not needed
; anymore. The code is position independent.
;
; Layout:
;   0x0000	this code
;   0x1000	command line, written by bootm
;   0x2000	vmlinux.bin
;
; A4 and B4 are passed on to the kernel.
;
#define KERNEL_BASE	CONFIG_KERNEL_RAM_BASE_ADDRESS

#define L2WBINV		0x01845004
#define L1PINV		0x01845028
#define L1DWBINV	0x01845044

	;; copy B0 words from B9 to B16
	.macro COPY_WORDS label
\label:
	LDW	.D2T2	*B9++,B1
	SUB	.L2	B0,1,B0
	NOP	3
	STW	.D2T2	B1,*B16++
 [B0]	BNOP	.S2	\label,5
	.endm

	.macro WAIT_CACHE reg label
	MVKL	.S2	\reg,B5
	MVKH	.S2	\reg,B5
	MVK	.S2	1,B1
	STW	.D2T2	B1,*B5
\label:
	LDW	.D2T2	*B5,B1
	NOP	4
	AND	.L2	1,B1,B1
 [B1]	BNOP	.S2	\label,5
	.endm

	.text
	.align 5
	.global _start
_start:
	MVC	.S2	CSR,B5
	CLR	.S2	B5,0,1,B5
	MVC	.S2	B5,CSR

	ADDKPC	.S2	_start,B6,0
	MVK	.S2	0x1000,B7
	ADD	.L2	B6,B7,B8		; command line
	ADD	.L2	B8,B7,B9		; kernel

	ADDKPC	.S2	kernel_words,B5,0
	LDW	.D2T2	*B5,B0
	MVKL	.S2	KERNEL_BASE,B16
	MVKH	.S2	KERNEL_BASE,B16
	NOP	2
	COPY_WORDS copy_kernel

	MV	.L2	B8,B9
	MVKL	.S2	KERNEL_BASE + 0x1000,B16
	MVKH	.S2	KERNEL_BASE + 0x1000,B16
	MVK	.S2	256,B0
	COPY_WORDS copy_cmdline

	WAIT_CACHE L1DWBINV,wait_l1d
	WAIT_CACHE L2WBINV,wait_l2
	WAIT_CACHE L1PINV,wait_l1p

	MVKL	.S2	KERNEL_BASE,B5
	MVKH	.S2	KERNEL_BASE,B5
	BNOP	.S2	B5,5

	.align 2
kernel_words:
	.word	(kernel_end - kernel_start) / 4

	.org	0x1000
	.fill	0x1000, 1, 0

kernel_start:
	.incbin	"arch/c6x/boot/vmlinux.bin"
	.align 2
kernel_end:
