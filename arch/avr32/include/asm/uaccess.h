/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (C) 2004-2006 Atmel Corporation
 */
#ifndef __ASM_AVR32_UACCESS_H
#define __ASM_AVR32_UACCESS_H

#include <linux/errno.h>
#include <linux/string.h>
#include <asm/processor.h>
#include <asm/extable.h>
#include <asm-generic/access_ok.h>

/* Generic arbitrary sized copy. Return the number of bytes NOT copied */
extern __kernel_size_t __copy_user(void *to, const void *from,
				   __kernel_size_t n);
extern __kernel_size_t __clear_user(void __user *addr, __kernel_size_t size);

static inline unsigned long raw_copy_to_user(void __user *to, const void *from,
					     unsigned long n)
{
	return __copy_user((void __force *)to, from, n);
}

static inline unsigned long raw_copy_from_user(void *to,
					       const void __user *from,
					       unsigned long n)
{
	return __copy_user(to, (const void __force *)from, n);
}

static inline __kernel_size_t clear_user(void __user *addr,
					 __kernel_size_t size)
{
	might_fault();
	if (!access_ok(addr, size))
		return size;
	return __clear_user(addr, size);
}

extern long strncpy_from_user(char *dst, const char __user *src, long count);
extern long strnlen_user(const char __user *s, long n);

/*
 * These are the main single-value transfer routines.  They
 * automatically use the right size if we just have the right pointer
 * type.
 */
#define put_user(x, ptr)						\
({									\
	__typeof__(*(ptr)) __user *__pu_ptr = (ptr);			\
									\
	might_fault();							\
	access_ok(__pu_ptr, sizeof(*__pu_ptr)) ?			\
		__put_user((x), __pu_ptr) : -EFAULT;			\
})

#define get_user(x, ptr)						\
({									\
	const __typeof__(*(ptr)) __user *__gu_ptr = (ptr);		\
									\
	might_fault();							\
	access_ok(__gu_ptr, sizeof(*__gu_ptr)) ?			\
		__get_user((x), __gu_ptr) :				\
		((x) = (__force __typeof__(*(ptr)))0, -EFAULT);		\
})

extern int __get_user_bad(void);
extern int __put_user_bad(void);

/* An integer type wide enough for the value, without its qualifiers. */
#define __inttype(x) \
	__typeof__(__builtin_choose_expr(sizeof(x) > sizeof(0UL), 0ULL, 0UL))

#define __get_user(x, ptr)						\
({									\
	__inttype(*(ptr)) __gu_val = 0;					\
	const __typeof__(*(ptr)) __user *__gu_addr = (ptr);		\
	int __gu_err = 0;						\
									\
	__get_user_size(__gu_val, __gu_addr, sizeof(*(ptr)), __gu_err);	\
	(x) = (__force __typeof__(*(ptr)))__gu_val;			\
	__gu_err;							\
})

#define __put_user(x, ptr)						\
({									\
	__typeof__(*(ptr)) __pu_val = (x);				\
	__typeof__(*(ptr)) __user *__pu_addr = (ptr);			\
	int __pu_err = 0;						\
									\
	__put_user_size(__pu_val, __pu_addr, sizeof(*(ptr)), __pu_err);	\
	__pu_err;							\
})

#define __get_user_size(val, ptr, size, err)				\
do {									\
	switch (size) {							\
	case 1: __get_user_asm("ub", val, ptr, err); break;		\
	case 2: __get_user_asm("uh", val, ptr, err); break;		\
	case 4: __get_user_asm("w", val, ptr, err); break;		\
	case 8:								\
		if (__copy_user(&(val), (__force const void *)(ptr), 8)) { \
			(val) = 0;					\
			(err) = -EFAULT;				\
		}							\
		break;							\
	default: (err) = __get_user_bad(); break;			\
	}								\
} while (0)

#define __put_user_size(val, ptr, size, err)				\
do {									\
	switch (size) {							\
	case 1: __put_user_asm("b", ptr, val, err); break;		\
	case 2: __put_user_asm("h", ptr, val, err); break;		\
	case 4: __put_user_asm("w", ptr, val, err); break;		\
	case 8:								\
		if (__copy_user((__force void *)(ptr), &(val), 8))	\
			(err) = -EFAULT;				\
		break;							\
	default: (err) = __put_user_bad(); break;			\
	}								\
} while (0)

#define __get_user_asm(suffix, __gu_val, ptr, __gu_err)			\
	asm volatile(							\
		"1:	ld." suffix "	%1, %3			\n"	\
		"2:						\n"	\
		"	.subsection 1				\n"	\
		"3:	mov	%0, %4				\n"	\
		"	mov	%1, 0				\n"	\
		"	rjmp	2b				\n"	\
		"	.subsection 0				\n"	\
		"	.section __ex_table, \"a\"		\n"	\
		"	.long	1b, 3b				\n"	\
		"	.previous				\n"	\
		: "=r"(__gu_err), "=r"(__gu_val)			\
		: "0"(__gu_err), "m"(*(__force const __typeof__(*(ptr)) *)(ptr)), \
		  "i"(-EFAULT))

#define __put_user_asm(suffix, ptr, __pu_val, __gu_err)			\
	asm volatile(							\
		"1:	st." suffix "	%1, %3			\n"	\
		"2:						\n"	\
		"	.subsection 1				\n"	\
		"3:	mov	%0, %4				\n"	\
		"	rjmp	2b				\n"	\
		"	.subsection 0				\n"	\
		"	.section __ex_table, \"a\"		\n"	\
		"	.long	1b, 3b				\n"	\
		"	.previous				\n"	\
		: "=r"(__gu_err), "=m"(*(__force __typeof__(*(ptr)) *)(ptr)) \
		: "0"(__gu_err), "r"(__pu_val), "i"(-EFAULT))

/* the kernel and the user addresses are in the same address space */
#define __get_kernel_nofault(dst, src, type, err_label)			\
do {									\
	__inttype(type) __kr_val = 0;					\
	const type *__kr_src = (const type *)(src);			\
	int __kr_err = 0;						\
									\
	__get_user_size(__kr_val, __kr_src, sizeof(type), __kr_err);	\
	if (unlikely(__kr_err))						\
		goto err_label;						\
	*(type *)(dst) = (__force type)__kr_val;			\
} while (0)

#define __put_kernel_nofault(dst, src, type, err_label)			\
do {									\
	type __kr_val = *(type *)(src);					\
	type *__kr_dst = (type *)(dst);					\
	int __kr_err = 0;						\
									\
	__put_user_size(__kr_val, __kr_dst, sizeof(type), __kr_err);	\
	if (unlikely(__kr_err))						\
		goto err_label;						\
} while (0)

#endif /* __ASM_AVR32_UACCESS_H */
