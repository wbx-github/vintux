/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef _ASM_UBICOM32_UACCESS_H
#define _ASM_UBICOM32_UACCESS_H

#include <linux/errno.h>
#include <linux/string.h>
#include <asm/extable.h>
#include <asm/ubicom32.h>

#include <asm-generic/access_ok.h>

extern unsigned long __copy_user(void *to, const void *from, unsigned long size);
extern unsigned long __clear_user(void __user *to, unsigned long size);

extern int __put_user_bad(void);
extern int __get_user_bad(void);

/*
 * The address of the load or store goes to __ex_table together with the
 * address of the fixup code.  do_page_fault() continues there on a fault.
 */
#define __put_user_asm(x, addr, op, errvar)				\
	asm volatile (							\
	"1:	" op "	(%[ptr]), %[val]	\n\t"			\
	"2:					\n\t"			\
	".section .fixup, \"ax\"		\n\t"			\
	"3:	movei	%[err], #" __stringify(-EFAULT) "	\n\t"			\
	"	call	%[tmp], 2b		\n\t"			\
	".previous				\n\t"			\
	".section __ex_table, \"a\"		\n\t"			\
	".word 1b, 3b				\n\t"			\
	".previous				\n\t"			\
		: [err] "+d" (errvar), [tmp] "=&a" (__pu_tmp)		\
		: [ptr] "a" (addr), [val] "d" (x)			\
	)

#define __get_user_asm(x, addr, op, errvar)				\
	asm volatile (							\
	"1:	" op "	%[val], (%[ptr])	\n\t"			\
	"2:					\n\t"			\
	".section .fixup, \"ax\"		\n\t"			\
	"3:	movei	%[err], #" __stringify(-EFAULT) "	\n\t"			\
	"	movei	%[val], #0		\n\t"			\
	"	call	%[tmp], 2b		\n\t"			\
	".previous				\n\t"			\
	".section __ex_table, \"a\"		\n\t"			\
	".word 1b, 3b				\n\t"			\
	".previous				\n\t"			\
		: [err] "+d" (errvar), [tmp] "=&a" (__gu_tmp),		\
		  [val] "=&d" (x)					\
		: [ptr] "a" (addr)					\
	)

#define __put_user(x, ptr)						\
({									\
	int __pu_err = 0;						\
	void *__pu_tmp;							\
	__typeof__(*(ptr)) __pu_val = (x);				\
	const __typeof__(*(ptr)) __user *__pu_ptr = (ptr);		\
	__chk_user_ptr(__pu_ptr);					\
	switch (sizeof(*(ptr))) {					\
	case 1:								\
		__put_user_asm(*(u8 *)&__pu_val, __pu_ptr, "move.1", __pu_err); \
		break;							\
	case 2:								\
		__put_user_asm(*(u16 *)&__pu_val, __pu_ptr, "move.2", __pu_err); \
		break;							\
	case 4:								\
		__put_user_asm(*(u32 *)&__pu_val, __pu_ptr, "move.4", __pu_err); \
		break;							\
	case 8:								\
		if (__copy_user((__force void *)__pu_ptr, &__pu_val, 8)) \
			__pu_err = -EFAULT;				\
		break;							\
	default:							\
		__pu_err = __put_user_bad();				\
	}								\
	(void)__pu_tmp;							\
	__pu_err;							\
})

#define __get_user(x, ptr)						\
({									\
	int __gu_err = 0;						\
	void *__gu_tmp;							\
	const __typeof__(*(ptr)) __user *__gu_ptr = (ptr);		\
	__chk_user_ptr(__gu_ptr);					\
	switch (sizeof(*(ptr))) {					\
	case 1: {							\
		unsigned int __gu_val;					\
		__get_user_asm(__gu_val, __gu_ptr, "move.1", __gu_err);	\
		(x) = (__force __typeof__(*(ptr)))(unsigned long)(u8)__gu_val;		\
		break;							\
	}								\
	case 2: {							\
		unsigned int __gu_val;					\
		__get_user_asm(__gu_val, __gu_ptr, "move.2", __gu_err);	\
		(x) = (__force __typeof__(*(ptr)))(unsigned long)(u16)__gu_val;	\
		break;							\
	}								\
	case 4: {							\
		unsigned int __gu_val;					\
		__get_user_asm(__gu_val, __gu_ptr, "move.4", __gu_err);	\
		(x) = (__force __typeof__(*(ptr)))__gu_val;		\
		break;							\
	}								\
	case 8: {							\
		union {							\
			u64 l;						\
			__typeof__(*(ptr)) t;				\
		} __gu_val = { .l = 0 };				\
		if (__copy_user(&__gu_val.l, (__force void *)__gu_ptr, 8)) { \
			__gu_val.l = 0;					\
			__gu_err = -EFAULT;				\
		}							\
		(x) = __gu_val.t;					\
		break;							\
	}								\
	default:							\
		__gu_err = __get_user_bad();				\
	}								\
	(void)__gu_tmp;							\
	__gu_err;							\
})

#define put_user(x, ptr)						\
({									\
	__typeof__(*(ptr)) __user *__pu_addr = (ptr);			\
	might_fault();							\
	access_ok(__pu_addr, sizeof(*__pu_addr)) ?			\
		__put_user((__typeof__(*(ptr)))(x), __pu_addr) : -EFAULT; \
})

#define get_user(x, ptr)						\
({									\
	const __typeof__(*(ptr)) __user *__gu_addr = (ptr);		\
	might_fault();							\
	access_ok(__gu_addr, sizeof(*__gu_addr)) ?			\
		__get_user((x), __gu_addr) :				\
		((x) = (__force __typeof__(*(ptr)))0, -EFAULT);		\
})

static inline unsigned long
raw_copy_from_user(void *to, const void __user *from, unsigned long n)
{
	return __copy_user(to, (__force const void *)from, n);
}

static inline unsigned long
raw_copy_to_user(void __user *to, const void *from, unsigned long n)
{
	return __copy_user((__force void *)to, from, n);
}

#define INLINE_COPY_FROM_USER
#define INLINE_COPY_TO_USER

static inline unsigned long clear_user(void __user *to, unsigned long n)
{
	might_fault();
	if (!access_ok(to, n))
		return n;
	return __clear_user(to, n);
}

extern long strncpy_from_user(char *dst, const char __user *src, long count);
extern long strnlen_user(const char __user *str, long n);

#endif /* _ASM_UBICOM32_UACCESS_H */
