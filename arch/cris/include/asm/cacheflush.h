/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _CRIS_CACHEFLUSH_H
#define _CRIS_CACHEFLUSH_H

/*
 * The cache doesn't need to be flushed when TLB entries change because the
 * cache is mapped to physical memory, not virtual memory, and the
 * instruction cache snoops.
 */
#include <asm-generic/cacheflush.h>

#endif /* _CRIS_CACHEFLUSH_H */
