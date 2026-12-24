// SPDX-License-Identifier: GPL-2.0
#include <linux/export.h>
#include <linux/string.h>

void *memset(void *s, int c, size_t n)
{
	unsigned char *cs = s;

	if (n >= 16) {
		unsigned long *ls;
		unsigned long l = (c & 0xff) * 0x01010101UL;

		while ((unsigned long)cs & 3) {
			*cs++ = c;
			n--;
		}

		ls = (unsigned long *)cs;
		while (n >= 16) {
			ls[0] = l;
			ls[1] = l;
			ls[2] = l;
			ls[3] = l;
			ls += 4;
			n -= 16;
		}
		cs = (unsigned char *)ls;
	}

	while (n--)
		*cs++ = c;

	return s;
}
EXPORT_SYMBOL(memset);
