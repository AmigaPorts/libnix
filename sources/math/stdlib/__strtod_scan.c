#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stddef.h>
#include "../stdio/ami_printf_math.h"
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

/* The value of the digit C, or more than 9 if it is none.  */
static inline unsigned digit(char c) {
	return (unsigned char) c - '0';
}

/* Adds the exponent at P, after its letter, to *EXP and returns its end, or
   NULL if it has no digits.  */
static const char *exponent(const char *p, int *exp) {
	int neg = *p == '-', e = 0;

	if (*p == '-' || *p == '+')
		p++;
	if (digit(*p) > 9)
		return NULL;
	for (; digit(*p) <= 9; p++)
		/* far out of range already: keep it from overflowing */
		if (e < 100000)
			e = e * 10 + digit(*p);
	*exp += neg ? -e : e;
	return p;
}

/* The digits at P as an integer in LV, which is 0, to be scaled by 10^*EXP,
   which is 0 too.  Returns their end, or NULL if there are none.  */
static const char *decimal(const char *p, LDL *lv, int *exp) {
	static const unsigned long pow10[] = {
		1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000
	};
	/* the first nine significant digits, and the next nine */
	unsigned long hi = 0, lo = 0;
	int n = 0, point = 0, any = 0, full = 0;

	for (;; p++) {
		unsigned d = digit(*p);

		if (d > 9) {
			if (point || *p != __decimalpoint[0])
				break;
			point = 1;
			continue;
		}
		any = 1;
		if (n < 9) {
			hi = hi * 10 + d;
		} else if (n < 18) {
			lo = lo * 10 + d;
		} else {
			if (n == 18) {
				unsigned long long v = (unsigned long long) hi * pow10[9] + lo;

				lv->l.middle = v >> 32;
				lv->l.low = v;
			}
			if (full || !__LDL_mul_10_add(lv, d)) {
				/* Below the 96 bits: it only scales the value, and breaks
				   a tie when it is not 0.  */
				full = 1;
				lv->l.low |= d != 0;
				*exp += !point;
				continue;
			}
		}
		*exp -= point;
		if (n || d)
			n++;
	}
	if (n <= 9) {
		lv->l.low = hi;
	} else if (n <= 18) {
		unsigned long long v = (unsigned long long) hi * pow10[n - 9] + lo;

		lv->l.middle = v >> 32;
		lv->l.low = v;
	}
	return any ? p : NULL;
}

/* The same for hex digits, with a scale of 2^*EXP.  */
static const char *hex(const char *p, LDL *lv, int *exp) {
	int point = 0, any = 0;

	for (;; p++) {
		unsigned d = digit(*p);

		if (d > 9) {
			d = (unsigned char) (*p | 0x20) - 'a';
			if (d > 5) {
				if (point || *p != __decimalpoint[0])
					break;
				point = 1;
				continue;
			}
			d += 10;
		}
		any = 1;
		if (!__LDL_mul_16_add(lv, d))
			*exp += point ? 0 : 4;
		else if (point)
			*exp -= 4;
	}
	return any ? p : NULL;
}

/* The end of the number at S, after the white space and the sign, or NULL if
   there is none: the longest prefix that is a number, so an exponent letter
   belongs to it only when digits follow, and "0x" only when hex digits
   follow.  scanf() reads one character after the other, and fails on "1e" or
   "0x" instead: C99 7.19.6.2 footnote 245.  */
static const char *number(const char *s, LDL *lv) {
	const char *end, *p;
	int exp = 0;

	if (s[0] == '0' && (s[1] | 0x20) == 'x' && (end = hex(s + 2, lv, &exp))) {
		if ((*end | 0x20) == 'p' && (p = exponent(end + 1, &exp)))
			end = p;
		exp += __LDL_normalize(lv);
		lv->l.exp += exp;
		return end;
	}
	end = decimal(s, lv, &exp);
	if (end) {
		int top;

		if ((*end | 0x20) == 'e' && (p = exponent(end + 1, &exp)))
			end = p;
		top = __LDL_normalize(lv);
		lv->l.exp += top;
		if (exp && lv->l.high)
			*lv = pow10_ld(*lv, exp);
	}
	return end;
}

/* Stores X, and sets errno if it is out of range.  */
#define STORE(type, x) do { \
	type v = (x); \
	if (extreme && (v == 0 || isinf(v))) \
		errno = ERANGE; \
	*(type *) val = v; \
} while (0)

const char *__strtod_scan(const char *nptr, char type, void *val, int *neg) {
	LDL lv = { .l = { 0, 0, 0, 0 } };
	const char *s = nptr, *end;
	int extreme;

	while (isspace((unsigned char) *s))
		s++;
	*neg = *s == '-';
	if (*s == '-' || *s == '+')
		s++;

	if (digit(*s) > 9 && (match(s, "inf") || match(s, "nan"))) {
		float v = INFINITY;

		end = s + 3;
		if ((*s | 0x20) == 'i') {
			if (match(end, "inity"))
				end += 5;
		} else {
			v = NAN;
			if (*end == '(') {
				const char *p = end + 1;

				while (isalnum((unsigned char) *p) || *p == '_')
					p++;
				if (*p == ')')
					end = p + 1;
			}
		}
		if (type == 'f')
			*(float *) val = v;
		else if (type == 'd')
			*(double *) val = v;
		else
			*(long double *) val = v;
		return end;
	}

	end = number(s, &lv);
	if (!end) {
		*neg = 0;
		return nptr;
	}
	/* Not 0, and outside of what every type can hold, so it may become 0 or infinity.  */
	extreme = lv.l.high && (lv.l.exp < 16383 - 126 || lv.l.exp > 16383 + 126);
	if (type == 'f') {
		/* rounded once, not through double */
		__ldl_round_float(&lv);
		STORE(float, __ldl_to_double(&lv));
	} else if (type == 'd') {
		STORE(double, __ldl_to_double(&lv));
	} else {
		STORE(long double, __ldl_to_long_double(&lv));
	}
	return end;
}
