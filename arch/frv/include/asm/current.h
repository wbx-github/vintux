/* SPDX-License-Identifier: GPL-2.0-or-later */
/* current.h: FRV current task pointer
 *
 * Copyright (C) 2003 Red Hat, Inc. All Rights Reserved.
 * Written by David Howells (dhowells@redhat.com)
 */
#ifndef _ASM_CURRENT_H
#define _ASM_CURRENT_H

#ifndef __ASSEMBLER__

struct task_struct;

/*
 * dedicate GR29 to keeping the current task pointer
 */
register struct task_struct *__current asm("gr29");

#define get_current()	__current
#define current		get_current()

#else

#define CURRENT gr29

#endif

#endif /* _ASM_CURRENT_H */
