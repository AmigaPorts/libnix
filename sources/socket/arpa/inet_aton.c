/*
 * inet_aton() and inet_addr() from musl (src/network/inet_aton.c and
 * inet_addr.c), which is
 *
 * Copyright (c) 2005-2020 Rich Felker, et al.
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * Unlike musl, and like glibc and the BSDs, whitespace may follow the
 * address. Only ASCII whitespace: libnix's ctype table is Latin-1.
 *
 * Unlike musl with a 32-bit unsigned long, and like glibc, a part that
 * overflows strtoul() is rejected, rather than taken for 0xffffffff.
 */

#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <stdlib.h>

static int is_digit(char c)
{
	return (unsigned char)(c - '0') < 10;
}

static int is_space(char c)
{
	return c == ' ' || (c >= '\t' && c <= '\r');
}

int inet_aton(const char *s0, struct in_addr *dest)
{
	const char *s = s0;
	unsigned char *d = (void *)dest;
	unsigned long a[4] = { 0 };
	char *z;
	int i, saved = errno, overflow;

	for (i = 0; i < 4; i++) {
		errno = 0;
		a[i] = strtoul(s, &z, 0);
		overflow = errno == ERANGE;
		errno = saved;
		if (z == s || !is_digit(*s) || overflow) {
			return 0;
		}
		if (*z != '.') {
			if (*z && !is_space(*z)) {
				return 0;
			}
			break;
		}
		s = z + 1;
	}
	if (i == 4) {
		return 0;
	}
	switch (i) {
	case 0:
		a[1] = a[0] & 0xffffff;
		a[0] >>= 24;
		/* fall through */
	case 1:
		a[2] = a[1] & 0xffff;
		a[1] >>= 16;
		/* fall through */
	case 2:
		a[3] = a[2] & 0xff;
		a[2] >>= 8;
	}
	for (i = 0; i < 4; i++) {
		if (a[i] > 255) {
			return 0;
		}
	}
	if (d) {
		for (i = 0; i < 4; i++) {
			d[i] = a[i];
		}
	}
	return 1;
}

in_addr_t inet_addr(const char *p)
{
	struct in_addr a;

	if (!inet_aton(p, &a)) {
		return (in_addr_t)-1;
	}
	return a.s_addr;
}
