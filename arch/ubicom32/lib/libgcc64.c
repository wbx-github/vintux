// SPDX-License-Identifier: GPL-2.0+
/*
 * arch/ubicom32/lib/libgcc64.c
 *   64-bit integer helpers normally provided by libgcc.
 *
 * The kernel cannot link against the libgcc of a ubicom32-linux
 * toolchain, because that one is built for FDPIC user space.
 *
 * This file is part of the Ubicom32 Linux Kernel Port and is
 * distributed under the terms of the GNU General Public License,
 * version 2 or later.
 */
#include <linux/types.h>

typedef long long DItype;
typedef unsigned long long UDItype;
typedef int word_type;

struct DIstruct { int high; unsigned int low; };	/* big endian */
typedef union { struct DIstruct s; DItype ll; } DIunion;

DItype __ashldi3(DItype u, word_type b);
DItype __ashrdi3(DItype u, word_type b);
DItype __lshrdi3(DItype u, word_type b);
DItype __muldi3(DItype u, DItype v);
UDItype __udivdi3(UDItype n, UDItype d);
UDItype __umoddi3(UDItype n, UDItype d);
DItype __divdi3(DItype n, DItype d);
DItype __moddi3(DItype n, DItype d);

DItype __ashldi3(DItype u, word_type b)
{
	DIunion w, uu;
	word_type bm;

	if (b == 0)
		return u;
	uu.ll = u;
	bm = 32 - b;
	if (bm <= 0) {
		w.s.low = 0;
		w.s.high = (unsigned int)uu.s.low << -bm;
	} else {
		unsigned int carries = (unsigned int)uu.s.low >> bm;
		w.s.low = (unsigned int)uu.s.low << b;
		w.s.high = ((unsigned int)uu.s.high << b) | carries;
	}
	return w.ll;
}

DItype __ashrdi3(DItype u, word_type b)
{
	DIunion w, uu;
	word_type bm;

	if (b == 0)
		return u;
	uu.ll = u;
	bm = 32 - b;
	if (bm <= 0) {
		w.s.high = uu.s.high >> 31;
		w.s.low = uu.s.high >> -bm;
	} else {
		unsigned int carries = (unsigned int)uu.s.high << bm;
		w.s.high = uu.s.high >> b;
		w.s.low = ((unsigned int)uu.s.low >> b) | carries;
	}
	return w.ll;
}

DItype __lshrdi3(DItype u, word_type b)
{
	DIunion w, uu;
	word_type bm;

	if (b == 0)
		return u;
	uu.ll = u;
	bm = 32 - b;
	if (bm <= 0) {
		w.s.high = 0;
		w.s.low = (unsigned int)uu.s.high >> -bm;
	} else {
		unsigned int carries = (unsigned int)uu.s.high << bm;
		w.s.high = (unsigned int)uu.s.high >> b;
		w.s.low = ((unsigned int)uu.s.low >> b) | carries;
	}
	return w.ll;
}

static UDItype umul32x32(unsigned int a, unsigned int b)
{
	unsigned int al = a & 0xffff, ah = a >> 16;
	unsigned int bl = b & 0xffff, bh = b >> 16;
	unsigned int ll = al * bl, lh = al * bh, hl = ah * bl, hh = ah * bh;
	unsigned int mid = (ll >> 16) + (lh & 0xffff) + (hl & 0xffff);
	DIunion r;

	r.s.low = (ll & 0xffff) | (mid << 16);
	r.s.high = hh + (lh >> 16) + (hl >> 16) + (mid >> 16);
	return r.ll;
}

DItype __muldi3(DItype u, DItype v)
{
	DIunion w, uu, vv;

	uu.ll = u;
	vv.ll = v;
	w.ll = umul32x32(uu.s.low, vv.s.low);
	w.s.high += (unsigned int)uu.s.low * (unsigned int)vv.s.high
		  + (unsigned int)uu.s.high * (unsigned int)vv.s.low;
	return w.ll;
}

/* Shift-and-subtract division; uses only 32-bit operations so that it
   never calls back into the helpers above.  */
static UDItype udivmoddi4(UDItype n, UDItype d, UDItype *rem)
{
	DIunion nn, dd, q, r;
	int i;

	nn.ll = n;
	dd.ll = d;
	q.ll = 0;
	r.ll = 0;

	if (dd.s.high == 0 && nn.s.high == 0) {
		q.s.low = nn.s.low / dd.s.low;
		r.s.low = nn.s.low % dd.s.low;
	} else {
		for (i = 63; i >= 0; i--) {
			unsigned int bit;

			/* r <<= 1 */
			r.s.high = ((unsigned int)r.s.high << 1) | ((unsigned int)r.s.low >> 31);
			r.s.low <<= 1;
			/* r |= (n >> i) & 1 */
			bit = i >= 32 ? ((unsigned int)nn.s.high >> (i - 32)) & 1
				      : (nn.s.low >> i) & 1;
			r.s.low |= bit;
			/* if (r >= d) { r -= d; q |= 1 << i; } */
			if ((unsigned int)r.s.high > (unsigned int)dd.s.high ||
			    ((unsigned int)r.s.high == (unsigned int)dd.s.high &&
			     r.s.low >= dd.s.low)) {
				unsigned int borrow = r.s.low < dd.s.low;
				r.s.low -= dd.s.low;
				r.s.high = (unsigned int)r.s.high - (unsigned int)dd.s.high - borrow;
				if (i >= 32)
					q.s.high |= 1U << (i - 32);
				else
					q.s.low |= 1U << i;
			}
		}
	}
	if (rem)
		*rem = r.ll;
	return q.ll;
}

UDItype __udivdi3(UDItype n, UDItype d)
{
	return udivmoddi4(n, d, NULL);
}

UDItype __umoddi3(UDItype n, UDItype d)
{
	UDItype r;

	udivmoddi4(n, d, &r);
	return r;
}

DItype __divdi3(DItype n, DItype d)
{
	int neg = 0;
	UDItype q;

	if (n < 0) {
		n = -n;
		neg = !neg;
	}
	if (d < 0) {
		d = -d;
		neg = !neg;
	}
	q = udivmoddi4(n, d, NULL);
	return neg ? -(DItype)q : (DItype)q;
}

DItype __moddi3(DItype n, DItype d)
{
	int neg = 0;
	UDItype r;

	if (n < 0) {
		n = -n;
		neg = 1;
	}
	if (d < 0)
		d = -d;
	udivmoddi4(n, d, &r);
	return neg ? -(DItype)r : (DItype)r;
}
