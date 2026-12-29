// SPDX-License-Identifier: GPL-2.0
/* symbols that are defined in assembly, or that gcc refers to by itself */

#include <linux/export.h>
#include <linux/linkage.h>
#include <linux/string.h>
#include <linux/atomic.h>

#include <asm/setup.h>
#include <asm/page.h>
#include <asm/io.h>
#include <asm/bug.h>
#include <asm/delay.h>
#include <asm/cacheflush.h>

EXPORT_SYMBOL(memory_start);
EXPORT_SYMBOL(memory_end);

EXPORT_SYMBOL(frv_dcache_writeback);
EXPORT_SYMBOL(frv_cache_invalidate);
EXPORT_SYMBOL(frv_icache_invalidate);
EXPORT_SYMBOL(frv_cache_wback_inv);

EXPORT_SYMBOL(__delay_loops_MHz);

#if defined(CONFIG_BUG) && defined(CONFIG_GDBSTUB)
EXPORT_SYMBOL(__debug_bug_trap);
EXPORT_SYMBOL(__debug_bug_printk);
#endif

EXPORT_SYMBOL(memcpy);
EXPORT_SYMBOL(memset);

EXPORT_SYMBOL(__outsl_ns);
EXPORT_SYMBOL(__outsl_sw);
EXPORT_SYMBOL(__insl_ns);
EXPORT_SYMBOL(__insl_sw);

EXPORT_SYMBOL(__xchg_64);
EXPORT_SYMBOL(__cmpxchg_64);

/* libgcc functions, the prototypes are not the real ones */
extern void __ashldi3(void);
extern void __ashrdi3(void);
extern void __lshrdi3(void);
extern void __muldi3(void);
extern void __mulll(void);
extern void __umulll(void);
extern void __negdi2(void);
extern void __ucmpdi2(void);

EXPORT_SYMBOL(__ashldi3);
EXPORT_SYMBOL(__ashrdi3);
EXPORT_SYMBOL(__lshrdi3);
EXPORT_SYMBOL(__muldi3);
EXPORT_SYMBOL(__mulll);
EXPORT_SYMBOL(__umulll);
EXPORT_SYMBOL(__negdi2);
EXPORT_SYMBOL(__ucmpdi2);
