/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
// Copyright (C) 2005-2017 Andes Technology Corporation

#include <asm/unistd_32.h>

/* 64-bit arguments are passed in even/odd register pairs. */
#define __NR_sync_file_range2 84
#undef __NR_sync_file_range
