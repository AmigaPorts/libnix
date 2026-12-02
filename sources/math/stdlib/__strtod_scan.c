#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include "strtod_scan.h"

extern char *__decimalpoint;

/* Whether P starts with the lowercase W, in any case.  The NUL at the end of P never matches a
   letter of W, so this reads no further than that.  */
static int match(const char *p, const char *w) {
	while (*w)
		if ((*p++ | 0x20) != *w++)
			return 0;
	return 1;
}

/* The length of the subject sequence at S, after the white space and the
   sign, or 0 if there is none.  An exponent letter belongs to it only when
   digits follow, and "0x" only when hex digits follow.  *SCAN is set to the
   part sscanf() reads the value from: all of it but the "inity" of
   "infinity" and the "(...)" of "nan(...)".  */
static size_t subject(const char *s, size_t *scan) {
	const char *p = s, *q;
	int digits = 0, hex = 0;

	if (match(p, "inf")) {
		*scan = 3;
		return match(p + 3, "inity") ? 8 : 3;
	}
	if (match(p, "nan")) {
		*scan = 3;
		if (p[3] == '(') {
			for (q = p + 4; isalnum((unsigned char) *q) || *q == '_'; q++)
				;
			if (*q == ')')
				return q + 1 - s;
		}
		return 3;
	}
	if (p[0] == '0' && (p[1] | 0x20) == 'x') {
		for (q = p + 2; isxdigit((unsigned char) *q); q++)
			digits++;
		if (*q == __decimalpoint[0])
			for (q++; isxdigit((unsigned char) *q); q++)
				digits++;
		if (!digits) {
			*scan = 1;
			return 1;
		}
		p = q;
		hex = 1;
	} else {
		for (; isdigit((unsigned char) *p); p++)
			digits++;
		if (*p == __decimalpoint[0])
			for (p++; isdigit((unsigned char) *p); p++)
				digits++;
		if (!digits)
			return 0;
	}
	if ((*p | 0x20) == (hex ? 'p' : 'e')) {
		q = p + 1;
		if (*q == '+' || *q == '-')
			q++;
		if (isdigit((unsigned char) *q)) {
			while (isdigit((unsigned char) *++q))
				;
			p = q;
		}
	}
	*scan = p - s;
	return p - s;
}

/* scanf() stops a float at the first character that cannot continue it, and
   fails if what it read so far is no number, as "1e" or "0x": C99 7.19.6.2
   footnote 245.  strtod() takes the longest prefix that is one instead, so
   it finds the sequence itself, and gives sscanf() its length as the field
   width.  */
const char *__strtod_scan(const char *nptr, const char *conv, void *val, int *neg) {
	const char *s = nptr;
	char fmt[16], digits[12], *f = fmt, *d = digits;
	size_t len, scan;

	while (isspace((unsigned char) *s))
		s++;
	*neg = *s == '-';
	if (*s == '-' || *s == '+')
		s++;
	len = subject(s, &scan);
	if (!len) {
		*neg = 0;
		return nptr;
	}

	*f++ = '%';
	do
		*d++ = '0' + scan % 10;
	while (scan /= 10);
	while (d > digits)
		*f++ = *--d;
	while ((*f++ = *conv++))
		;
	sscanf(s, fmt, val);
	return s + len;
}
