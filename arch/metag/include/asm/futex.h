/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_METAG_FUTEX_H
#define _ASM_METAG_FUTEX_H

#include <asm-generic/futex.h>

#ifdef CONFIG_SMP

#include <asm/cacheflush.h>
#include <asm/global_lock.h>

/*
 * LOCK2 keeps the other hardware threads from accessing memory.  Userland may
 * use LNKGET and LNKSET, which can go around the cache, so don't let the cache
 * get in the way.
 */
static inline int
futex_atomic_cmpxchg_inatomic(u32 *uval, u32 __user *uaddr, u32 oldval,
			      u32 newval)
{
	unsigned long flags;
	int ret;

	if (!access_ok(uaddr, sizeof(u32)))
		return -EFAULT;

	__global_lock2(flags);
	metag_data_cache_flush((__force void *)uaddr, sizeof(u32));
	ret = futex_atomic_cmpxchg_inatomic_local(uval, uaddr, oldval, newval);
	metag_data_cache_flush((__force void *)uaddr, sizeof(u32));
	__global_unlock2(flags);

	return ret;
}

static inline int
arch_futex_atomic_op_inuser(int op, u32 oparg, int *oval, u32 __user *uaddr)
{
	unsigned long flags;
	int ret;

	if (!access_ok(uaddr, sizeof(u32)))
		return -EFAULT;

	__global_lock2(flags);
	metag_data_cache_flush((__force void *)uaddr, sizeof(u32));
	ret = futex_atomic_op_inuser_local(op, oparg, oval, uaddr);
	metag_data_cache_flush((__force void *)uaddr, sizeof(u32));
	__global_unlock2(flags);

	return ret;
}

#endif /* CONFIG_SMP */

#endif /* _ASM_METAG_FUTEX_H */
