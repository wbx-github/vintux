// SPDX-License-Identifier: GPL-2.0
#include <linux/export.h>
#include <linux/string.h>

void *memcpy(void *to, const void *from, size_t n)
{
	unsigned char *c_to = to;
	const unsigned char *c_from = from;

	if (n >= 16 && !(((unsigned long)to ^ (unsigned long)from) & 3)) {
		unsigned long *l_to;
		const unsigned long *l_from;

		while ((unsigned long)c_to & 3) {
			*c_to++ = *c_from++;
			n--;
		}

		l_to = (unsigned long *)c_to;
		l_from = (const unsigned long *)c_from;

		while (n >= 8 * 4) {
			l_to[0] = l_from[0];
			l_to[1] = l_from[1];
			l_to[2] = l_from[2];
			l_to[3] = l_from[3];
			l_to[4] = l_from[4];
			l_to[5] = l_from[5];
			l_to[6] = l_from[6];
			l_to[7] = l_from[7];
			l_to += 8;
			l_from += 8;
			n -= 8 * 4;
		}
		while (n >= 4) {
			*l_to++ = *l_from++;
			n -= 4;
		}

		c_to = (unsigned char *)l_to;
		c_from = (const unsigned char *)l_from;
	}

	while (n--)
		*c_to++ = *c_from++;

	return to;
}
EXPORT_SYMBOL(memcpy);
