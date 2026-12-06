/* ==========================================================================
 *  __printf_impl.h -- shared engine for vfprintf / vfwprintf
 *
 *  Include this once from a .c file that first defines:
 *
 *      PRINTF_WIDE   0 = narrow (char),   1 = wide (wchar_t)
 *
 *  FULL_SPECIFIERS (external, -DFULL_SPECIFIERS) enables the float family
 *  %a %A %e %E %f %F %g %G, including long double, and pulls in the math
 *  helpers (ami_printf_math.h).  The plain build leaves it undefined; the
 *  -lm build defines it.  The same source file is compiled twice, once per
 *  archive, and the linker picks the variant by archive order.
 *
 *  Long double layout (Motorola 80-bit extended, packed in 96 bits):
 *      bytes 0-1  : sign | 15-bit biased exponent (bias 16383)
 *      bytes 2-3  : padding -- completely ignored by the FPU
 *      bytes 4-11 : 64-bit mantissa with EXPLICIT integer bit in b63
 *
 * --------------------------------------------------------------------------
 *  Copyright and license
 * --------------------------------------------------------------------------
 *
 *  This file is part of the libnix C library for AmigaOS / m68k.
 *
 *  libnix is public domain.  As far as the law allows, this software comes
 *  as is, without any warranty or condition, and no contributor will be
 *  liable to anyone for any damages related to this software or this
 *  license, under any kind of legal claim.
 *
 *  Author: Stefan "Bebbo" Franke
 *
 * ========================================================================== */

#ifndef __PRINTF_IMPL_H
#define __PRINTF_IMPL_H

/* ======================================================================
 * SECTION: parameter check, character family, wide/narrow glue
 * ==================================================================== */

#ifndef PRINTF_WIDE
# error "Define PRINTF_WIDE (0 or 1) before including __printf_impl.h"
#endif

#if PRINTF_WIDE
  #include <wchar.h>
  #include <wctype.h>
  #define TCHAR           wchar_t
  #define PRINTF_FN       __vfwprintf_total_size
  #define PRINTF_ISDIGIT  iswdigit
  #define PRINTF_STRLEN   wcslen
  #define PRINTF_PUT      putwc
  #define PRINTF_EOF      WEOF
  #define PRINTF_L(c)     L##c
  #define STR_NULL        L"(null)"
  #define STR_FMT_PCT     L"%"
  #define HEX_LOWER       L"0123456789abcdef"
  #define HEX_UPPER       L"0123456789ABCDEF"
#else
  #include <string.h>
  #define TCHAR           char
  #define PRINTF_FN       __vfprintf_total_size
  #define PRINTF_ISDIGIT  isdigit
  #define PRINTF_STRLEN   strlen
  #define PRINTF_PUT      putc
  #define PRINTF_EOF      EOF
  #define PRINTF_L(c)     c
  #define STR_NULL        "(null)"
  #define STR_FMT_PCT     "%"
  #define HEX_LOWER       "0123456789abcdef"
  #define HEX_UPPER       "0123456789ABCDEF"
#endif

/* ======================================================================
 * SECTION: common includes
 * ==================================================================== */

#include <ctype.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <limits.h>
#include <math.h>
#include <float.h>
#include <stdio.h>

#ifdef FULL_SPECIFIERS
#include "../../math/stdio/ami_printf_math.h"
extern unsigned char *__decimalpoint;
#endif
extern unsigned __ulldivus(unsigned long long *llp, unsigned short n);

/* ======================================================================
 * SECTION: character constants
 * ==================================================================== */

#define CX_0     PRINTF_L('0')
#define CX_1     PRINTF_L('1')
#define CX_5     PRINTF_L('5')
#define CX_9     PRINTF_L('9')
#define CX_a     PRINTF_L('a')
#define CX_A     PRINTF_L('A')
#define CX_c     PRINTF_L('c')
#define CX_d     PRINTF_L('d')
#define CX_e     PRINTF_L('e')
#define CX_E     PRINTF_L('E')
#define CX_f     PRINTF_L('f')
#define CX_F     PRINTF_L('F')
#define CX_g     PRINTF_L('g')
#define CX_G     PRINTF_L('G')
#define CX_h     PRINTF_L('h')
#define CX_i     PRINTF_L('i')
#define CX_j     PRINTF_L('j')
#define CX_l     PRINTF_L('l')
#define CX_L     PRINTF_L('L')
#define CX_n     PRINTF_L('n')
#define CX_m     PRINTF_L('m')
#define CX_o     PRINTF_L('o')
#define CX_p     PRINTF_L('p')
#define CX_P     PRINTF_L('P')
#define CX_s     PRINTF_L('s')
#define CX_S     PRINTF_L('S')
#define CX_u     PRINTF_L('u')
#define CX_x     PRINTF_L('x')
#define CX_X     PRINTF_L('X')
#define CX_z     PRINTF_L('z')
#define CX_t     PRINTF_L('t')
#define CX_dot   PRINTF_L('.')
#define CX_minus PRINTF_L('-')
#define CX_plus  PRINTF_L('+')
#define CX_space PRINTF_L(' ')
#define CX_star  PRINTF_L('*')
#define CX_pct   PRINTF_L('%')
#define CX_quote PRINTF_L('\'')

/* The value of a hex digit from HEX_LOWER or HEX_UPPER */
#define HEXVAL(c) ((c) <= CX_9 ? (c) - CX_0 : ((c) & ~0x20) - CX_A + 10)

/* ======================================================================
 * SECTION: output macro
 * ==================================================================== */

/* Output one character and handle stream errors.
 *
 * A string stream (the snprintf/swprintf family) that is full keeps counting:
 * C99 says the return value is the length the output would have had, and
 * callers size a buffer with vsnprintf(NULL, 0, ...) on the strength of that.
 * putc/putwc on a full __SSTR stream returns EOF/WEOF from __swbuf without
 * touching the buffer, so only the count goes on.  EOF/WEOF from a real
 * stream is still an error. */
#define OUT(c)  do { \
    if (PRINTF_PUT((c), stream) == PRINTF_EOF && !(stream->_flags & __SSTR)) { \
        __STDIO_UNLOCK(stream); \
        return -1; \
    } \
    outcount++; \
} while(0)
#define TOUT(c) *outp++ = (c)
#define EOUT(c) *oute++ = (c)
/* character i of a string of the other width, as a TCHAR */
#if PRINTF_WIDE
#define OTHER_CHAR(p, i) ((TCHAR)(unsigned char)((const char *)(p))[i])
#else
#define OTHER_CHAR(p, i) ((TCHAR)(unsigned char)((const wchar_t *)(p))[i])
#endif

/* ======================================================================
 * SECTION: scratch-buffer sizing
 * ==================================================================== */

/* Worst-case element requirements per numeric family -> shared scratch buf */
#define MININTSIZE     (sizeof(unsigned long long) * CHAR_BIT / 3 + 1)
#define MINPOINTSIZE   (sizeof(void *) * CHAR_BIT / 4 + 1)

#ifdef FULL_SPECIFIERS
#  define MINFLOATSIZE (DBL_DIG + 5)
#  define FLOAT_DIGBUF (LD_DIGS + 6)                /* digit buffer for %f/%e/%g    */
#  define FLOAT_OUTBUF (FLOAT_DIGBUF + 24)          /* + sign, "0x", dot, exponent  */
#else
#  define MINFLOATSIZE 0
#  define FLOAT_DIGBUF 1
#  define FLOAT_OUTBUF 1
#endif

#define REQUIREDBUFFER ((MININTSIZE > MINPOINTSIZE                                        \
                            ? (MININTSIZE > MINFLOATSIZE ? MININTSIZE : MINFLOATSIZE)    \
                            : (MINPOINTSIZE > MINFLOATSIZE ? MINPOINTSIZE : MINFLOATSIZE))+8)

#ifdef FULL_SPECIFIERS
#  if PRINTF_WIDE
#    define FLOAT_OUTBUF_MIN 128
#  else
#    define FLOAT_OUTBUF_MIN (FLOAT_OUTBUF < 64 ? 64 : FLOAT_OUTBUF)
#  endif
#else
#  define FLOAT_OUTBUF_MIN 1
#endif

/* The largest width and precision: 1 GB of output, and small enough that
 * sums of them and of the digit counts don't overflow an int.            */
#define PRINTF_MAX 0x3fffffff

/* ======================================================================
 * SECTION: flags, piece list, digit tables
 * ==================================================================== */

/* Flag bits; index in flagc[] == bit number.                           */
#define ALTERNATEFLAG  1        /* '#'   */
#define ZEROPADFLAG    2        /* '0'   */
#define LALIGNFLAG     4        /* '-'   */
#define BLANKFLAG      8        /* ' '   */
#define SIGNFLAG       16       /* '+'   */
#define HAS_PRECI      32       /* '.' seen */

static const TCHAR flagc[] = {
    PRINTF_L('#'), CX_0, PRINTF_L('-'), PRINTF_L(' '), CX_plus
};

/* A piece is a run of one repeated char, anchored at a TCHAR offset in
 * outbuffer.  Pieces are emitted strictly left to right, interleaved with
 * outbuffer content.  The array is kept sorted by startPos: the front pad
 * (if reserved) sits at index 0, value pieces follow in increasing order,
 * and a left-align tail pad (if any) is appended last. */
#define MAX_PIECES 8
struct piece {
    int   startPos;
    int   count;
    TCHAR c;
};

static const TCHAR lowertabel[] = {
    CX_0, CX_1, PRINTF_L('2'), PRINTF_L('3'), PRINTF_L('4'),
    CX_5, PRINTF_L('6'), PRINTF_L('7'), PRINTF_L('8'), CX_9,
    CX_a, PRINTF_L('b'), CX_c, CX_d, CX_e, CX_f
};
static const TCHAR uppertabel[] = {
    CX_0, CX_1, PRINTF_L('2'), PRINTF_L('3'), PRINTF_L('4'),
    CX_5, PRINTF_L('6'), PRINTF_L('7'), PRINTF_L('8'), CX_9,
    CX_A, PRINTF_L('B'), PRINTF_L('C'), PRINTF_L('D'), CX_E, CX_F
};

/* ======================================================================
 * SECTION: formatter core
 * ==================================================================== */

/* ======================================================================
 *  PRINTF_FN -- the formatter core.
 *  Returns the number of characters written, or -1 on stream error.
 * ==================================================================== */
/**
 *  Differs from vfprintf such that it returns total number of bytes that
 *  would've been written if there were sufficient space in file.
 *  Required for vsnprintf
 *
 *  The function is non-static on purpose: the same symbol is exported from
 *  both libnix.a (plain) and libm.a (FULL_SPECIFIERS).  Archive order on
 *  the link line picks the variant.
 */
int PRINTF_FN(FILE *stream, const TCHAR *format, va_list args) {
	unsigned long outcount = 0;
	__STDIO_LOCK(stream);
	while (*format) {
		/* ============================================================
		 * Ordinary characters: copy through unchanged.
		 * ========================================================== */
		if (*format != CX_pct) {
			OUT(*format++);
			continue;
		}
		/* ============================================================
		 * A '%' conversion begins here.
		 * ========================================================== */
		{
			int width = 0;
			int preci = -1; /* Sentinel value: no precision was specified. */
			short flags = 0;
			TCHAR type;
			TCHAR orig_type;
			TCHAR subtype = CX_i;
			TCHAR buffer1[4]; /* sign / radix prefix slot */
			TCHAR buffer[REQUIREDBUFFER + 8];
#ifdef FULL_SPECIFIERS
			TCHAR outbuffer[FLOAT_OUTBUF_MIN]; /* Float-path buffered output. */
			TCHAR *outp = outbuffer;
#endif
			TCHAR *buffer2 = buffer;
			/* buffer2 holds the other character width (%ls in the
			 * narrow printf, %s in the wide one), converted as it is
			 * printed */
			char other_width = 0;
			unsigned long size1 = 0, size2 = 0;
			const TCHAR *ptr = format + 1;
			int i, pad;
			/* ---- 1. flags -------------------------------------------
			 * Scan flagc[] repeatedly until a full pass finds no match
			 * (loop condition becomes false when i reaches the size).
			 * --------------------------------------------------------- */
			do {
				for (i = 0; i < (int) (sizeof(flagc) / sizeof(flagc[0])); i++)
					if (flagc[i] == *ptr) {
						flags |= 1 << i;
						ptr++;
						break;
					}
			} while (i < (int) (sizeof(flagc) / sizeof(flagc[0])));
			/* ---- 2. field width: literal digits or '*' ---------------
			 * Width and precision saturate at PRINTF_MAX, so the sums
			 * made of them can't overflow an int.                       */
			if (*ptr == CX_star) {
				signed int a;
				ptr++;
				a = va_arg(args, signed int);
				if (a < 0) { /* negative => left align   */
					flags |= LALIGNFLAG;
					width = a < -PRINTF_MAX ? PRINTF_MAX : -a;
				} else
					width = a > PRINTF_MAX ? PRINTF_MAX : a;
			} else {
				while (PRINTF_ISDIGIT(*ptr)) {
					int d = *ptr++ - CX_0;
					width = width > (PRINTF_MAX - d) / 10 ? PRINTF_MAX : width * 10 + d;
				}
			}
			/* ---- 3. precision: '.' digits or '.*' -------------------- */
			if (*ptr == CX_dot) {
				flags |= HAS_PRECI;
				ptr++;
				if (*ptr == CX_star) /* read precision from arguments */
				{
					signed int a;
					ptr++;
					a = va_arg(args, signed int);
					if (a >= 0) /* negative means "unset"   */
						preci = a > PRINTF_MAX ? PRINTF_MAX : a;
					else
						flags &= ~HAS_PRECI;
				} else {
					preci = 0;
					while (*ptr >= CX_0 && *ptr <= CX_9) {
						int d = *ptr++ - CX_0;
						preci = preci > (PRINTF_MAX - d) / 10 ? PRINTF_MAX : preci * 10 + d;
					}
				}
			}
			/* ---- 4. length modifier ----------------------------------
			 * Internal codes: 'h' = halfword, 'i' = hh (byte),
			 * 'l' = long, 'm' = ll / intmax, 0 = none.
			 * --------------------------------------------------------- */
			if (*ptr == CX_h || *ptr == CX_l || *ptr == CX_L || *ptr == CX_j || *ptr == CX_z || *ptr == CX_t) {
				subtype = *ptr++;
				if (*ptr == CX_h || *ptr == CX_l)
					++ptr, ++subtype;
			} else
				subtype = 0;
			orig_type = type = *ptr++;
			switch (type) {
			/* ========================================================
			 * Integer family: d i o p u x X
			 *======================================================== */
			case CX_d:
			case CX_i:
			case CX_o:
			case CX_p:
			case CX_u:
			case CX_x:
			case CX_X: {
				unsigned long long v;
				const TCHAR *tabel;
				int base;
				/* %p is spelled "%#lx" */
				if (type == CX_p) {
					subtype = CX_l; /* This is written as %#lx */
					type = CX_x;
					flags |= ALTERNATEFLAG;
				}
				if (type == CX_d || type == CX_i) {
					/* ---- signed: magnitude -> v, prefix -> buffer1 ---- */
					signed long long v2;
					/* Extract the argument with proper type */
					if (subtype == CX_l)
						v2 = va_arg(args, signed long);
					else if (subtype == CX_m || subtype == CX_j)
						v2 = va_arg(args, signed long long);
					else
						v2 = va_arg(args, signed int);
					/* Convert hh/h arguments to their specified width. */
					if (subtype == CX_h)
						v2 = (short) v2; /* Convert to signed short instead of masking the bits. */
					else if (subtype == CX_i)
						v2 = (signed char) v2; /* Convert to signed char instead of masking the bits. */
					/* Now v2 is correctly sign-extended */
					if (v2 < 0) {
						if (size1 < sizeof(buffer1) / sizeof(buffer1[0]))
							buffer1[size1++] = CX_minus;
						/* -LLONG_MIN cannot be negated in signed math    */
						v = (v2 == LLONG_MIN) ? (unsigned long long) LLONG_MAX + 1ULL : (unsigned long long) (-v2);
					} else {
						if (flags & SIGNFLAG)
							buffer1[size1++] = CX_plus;
						else if (flags & BLANKFLAG)
							buffer1[size1++] = CX_space;
						v = (unsigned long long) v2;
					}
				} else {
					/* ---- unsigned family ---- */
					if (subtype == CX_l)
						v = va_arg(args, unsigned long);
					else if (subtype == CX_m || subtype == CX_j)
						v = va_arg(args, unsigned long long);
					else
						v = va_arg(args, unsigned int);
					/*
					 * For unsigned types, bitmasks are correct because we want
					 * to truncate to the specified width (0-255 for char, 0-65535 for short)
					 */
					if (subtype == CX_h)
						v &= 0xffffULL;
					else if (subtype == CX_i)
						v &= 0xffULL;
					if (flags & ALTERNATEFLAG) {
						if (type == CX_o) {
							/*
							 * For octal with # flag:
							 * - If value is 0: just output "0" (no extra prefix)
							 * - If precision is specified and value is 0: don't add prefix
							 * - Otherwise add '0' prefix
							 */
							if (preci < 0 && v != 0) {
								if (size1 < sizeof(buffer1) / sizeof(buffer1[0]))
									buffer1[size1++] = CX_0;
							} else if (preci >= 0 && v != 0) {
								/* Precision specified and value non-zero: add prefix if needed */
								if (size1 < sizeof(buffer1) / sizeof(buffer1[0])) {
									buffer1[size1++] = CX_0;
									if (preci > 0)
										--preci;
								}
							}
							/* If v == 0, don't add prefix - just let the digit loop output "0" */
						} else if ((type == CX_x || type == CX_X) && v) {
							/* the precision counts the digits, not the 0x */
							if (size1 + 2 <= sizeof(buffer1) / sizeof(buffer1[0])) {
								buffer1[size1++] = CX_0;
								buffer1[size1++] = type;
							}
						}
					}
				}
				/* Divide down; digits land right-to-left in buffer.     */
				buffer2 = &buffer[sizeof(buffer) / sizeof(buffer[0])];
				base = (type == CX_x || type == CX_X) ? 16 : (type == CX_o) ? 8 : 10;
				tabel = (type != CX_X) ? lowertabel : uppertabel;
				do {
					if (buffer2 <= buffer) /* Prevent writing before the start of the buffer. */
						break;
					*--buffer2 = tabel[__ulldivus(&v, base)];
					size2++;
				} while (v);
				/* Explicit precision = minimum digit count and it turns
				 * off '0' padding.                                     */
				if (preci < 0)
					preci = 0;
				else
					flags &= ~ZEROPADFLAG;
				break;
			}
				/* ========================================================
				 * %c  (width-aware; %lc reads a wint_t)
				 *======================================================== */
			case CX_c: {
#if PRINTF_WIDE
				if (subtype == CX_l)              /* %lc: wint_t argument */
					buffer[0] = (TCHAR) va_arg(args, wint_t);
				else                              /* %c:  int argument     */
					buffer[0] = (TCHAR) va_arg(args, int);
#else
				if (subtype == CX_l) {            /* %lc: wint_t, narrow it */
					wint_t wc = va_arg(args, wint_t);
					buffer[0] = (TCHAR) wc;       /* truncation is the caller's problem */
				} else
					buffer[0] = (TCHAR) va_arg(args, int);
#endif
				buffer2 = buffer;
				size2 = 1;
				preci = 0;
				break;
			}
				/* ========================================================
				 * %s / %S / %ls  (NULL-safe, width-aware)
				 *======================================================== */
			case CX_s:
			case CX_S: {
#if PRINTF_WIDE
				/* Wide printf: %s and %S mean wchar_t*; %ls also wchar_t*.
				 * We follow the standard: %s is wchar_t* in wide printf. */
				if (type == CX_S)
					subtype = CX_l;           /* %S == %ls in wide printf */

				if (subtype == CX_l) {
					const wchar_t *ws = va_arg(args, const wchar_t *);
					if (ws == NULL) {
						buffer2 = STR_NULL;
						size2 = 6;
					} else {
						size2 = wcslen(ws);
						if (size2 > (unsigned long) preci) size2 = preci;
						buffer2 = (TCHAR *) ws;
					}
				} else {
					/* Non-standard but common: %s in wide printf as char*,
					 * widened as it is printed. */
					const char *s = va_arg(args, const char *);
					if (s == NULL) {
						buffer2 = STR_NULL;
						size2 = 6;
					} else {
						size2 = 0;
						while (size2 < (unsigned long) preci && s[size2])
							size2++;
						buffer2 = (TCHAR *) s;
						other_width = 1;
					}
				}
#else
				/* Narrow printf: %s is char*, %ls/%S is wchar_t* (narrowed). */
				if (type == CX_S)
					subtype = CX_l;           /* %S == %ls in narrow printf */

				if (subtype == CX_l) {
					const wchar_t *ws = va_arg(args, const wchar_t *);
					if (ws == NULL) {
						buffer2 = STR_NULL;
						size2 = 6;
					} else {
						/* narrowed as it is printed */
						size2 = 0;
						while (size2 < (unsigned long) preci && ws[size2])
							size2++;
						buffer2 = (TCHAR *) ws;
						other_width = 1;
					}
				} else {
					const char *s = va_arg(args, const char *);
					if (s == NULL) {
						buffer2 = STR_NULL;
						size2 = 6;
					} else {
						size2 = strlen(s);
						if (size2 > (unsigned long) preci) size2 = preci;
						buffer2 = (TCHAR *) s;
					}
				}
#endif
				preci = 0;
				break;
			}
#ifdef FULL_SPECIFIERS
				/* ========================================================
				 * Float family: a A e E f F g G
				 *
				 * Pipeline:
				 *   S1  fetch, strip sign into a TCHAR, classify specials
				 *       straight from the bit fields (no FPU compares)
				 *   S2  seed decimal exponent from the exponent field,
				 *       refine to [1,10) by scaling
				 *   S3  g/G style arbitration (fixed vs scientific)
				 *   S4  digit extraction + round-half-up
				 *   S5  trailing-zero trimming, width bookkeeping
				 *   S6  padded emission (piece-list interleave)
				 *======================================================== */
			case CX_a:
			case CX_A:
			case CX_f:
			case CX_e:
			case CX_E:
			case CX_g:
			case CX_G: {
				union _d_bits d;
				union _ld_bits lu; /* full-width ld operand */
				work_float_t ld_val; /* working precision     */
				int is_ld = (subtype == CX_L);
				short exponent = 0; /* power of ten          */
				int tie_unit = 0; /* power of ten of a tie */
				TCHAR sign = 0;
				const TCHAR *infnan = 0;
				TCHAR pad = ((flags & ZEROPADFLAG) && !(flags & LALIGNFLAG)) ? CX_0 : CX_space;
				const int MEANINGFUL_DIGITS = is_ld ? LD_DIGS : D_DIGS;
				/* -------- S1: load + make magnitude + specials ------- */
				if (is_ld) {
					long double raw_ld = va_arg(args, long double);
					lu.ld = raw_ld;
					ld_val = __LDL_from_long_double(raw_ld);   /* ignore sign*/
					if (_ld_signbit(lu)) {
						sign = CX_minus;
						lu.b.sign = 0; /* erase sign field      */
					} else if (flags & SIGNFLAG)
						sign = CX_plus;
					else if (flags & BLANKFLAG)
						sign = CX_space;
					if (_ld_isnan(lu)) {
						infnan = PRINTF_L("NaN");
						sign = 0; /* NaN carries no sign   */
					} else if (_ld_isinf(lu)) {
						infnan = PRINTF_L("inf");
					}
				} else {
					d.d = va_arg(args, double);
					ld_val = __LDL_from_double(d.d);
					if (_d_signbit(d)) {
						d.b.sign = 0;
						sign = CX_minus;
					} else if (flags & SIGNFLAG)
						sign = CX_plus;
					else if (flags & BLANKFLAG)
						sign = CX_space;
					if (_d_isnan(d)) {
						infnan = PRINTF_L("NaN");
						sign = 0;
					} else if (_d_isinf(d)) {
						infnan = PRINTF_L("inf");
					}
				}
				/* -------- S2: exponent extraction -------------------- */
				if (!infnan) {
					if (!is_ld ? !_d_iszero(d) : !_ld_iszero(lu)) {
						/* ld_val is normalized, so its exponent is the
						 * binary one of subnormals too. */
						int bit_exp = (int) (ld_val.l.exp - 16383);
						int normalized_exp;
						{
							unsigned long long e = (unsigned long long) (bit_exp >= 0 ? bit_exp : -bit_exp);
							normalized_exp = (int) ((e * LOG10_2_Q32 + (1ULL << 31)) >> 32);
							if (bit_exp < 0)
								normalized_exp = -normalized_exp;
						}
						tie_unit = __LDL_tie_unit(&ld_val);
						/* Use pow10_ld() for accurate initial scaling */
						ld_val = pow10_ld(ld_val, -normalized_exp);

						/* Fine-tune to [1,10) with minimal iterations */
						while (__LDL_cmp_10(&ld_val) > 0 && normalized_exp < 5000) {
							ld_val = __LDL_mul(ld_val, WORK_0_1);
							++normalized_exp;
						}

						while (__LDL_cmp_1(&ld_val) < 0 && normalized_exp > -5000) {
							__LDL_mul_10(&ld_val);
							--normalized_exp;
						}
						exponent = (short) normalized_exp;
					} else {
						exponent = 0;
					}
				}
				/* ------------------------------------------------------
				 * S3-S5: digit production, rounding, trimming, width
				 * ---------------------------------------------------- */
				{
					int pos = 0;
					int startPos = 0;
					short leading = 1;
					short killZero = 0;
					short rounds = 1; /* can the dropped digits round up? */
					int digits_to_compute = MEANINGFUL_DIGITS;
					short isg = 0;
					/* Piece list for this conversion.  Index 0 may be the
					 * reserved front pad (right-align only); value pieces
					 * follow in increasing startPos order; a left-align
					 * tail pad is appended at step 9. */
					struct piece pieces[MAX_PIECES];
					int npieces = 0;
#define PUSH(at, cnt, ch) do { \
    if ((cnt) > 0 && npieces < MAX_PIECES) \
        pieces[npieces++] = (struct piece){ .startPos = (at), .count = (cnt), .c = (ch) }; \
} while (0)

					/* 0. Reserve the front pad slot (always index 0) when
					 *    the pad goes before the value.  Its count is set
					 *    at step 9. */
					int pad_at = (width > 0 && !(flags & LALIGNFLAG) &&
					              pad == CX_0 && sign != 0) ? 1 : 0;
					pieces[npieces++] = (struct piece){ .startPos = pad_at, .count = 0, .c = pad };
					if (preci < 0) {
						if (type == CX_f || type == CX_F || type == CX_e || type == CX_E || type == CX_g || type == CX_G) {
							/* ISO C standard requires a default precision of 6 for floating-point formats */
							preci = 6;
						} else if (type == CX_a || type == CX_A) {
							/* -1 signals the hex formatter to output enough digits for an exact value */
							preci = -1;
						} else {
							preci = 1;
						}
					}
					if (!infnan) {
						int original_preci = (preci == 0) ? 1 : preci;
						if (type != CX_a && type != CX_A) {
							if (type == CX_g || type == CX_G) {
								isg = 1;
								if (exponent >= -4 && exponent < original_preci) {
									--type; /* Fixed-point 'f' or 'F' */
									/* Calculate digits_to_compute for %f. */
									if (flags & ALTERNATEFLAG) {
										/* With #, preci specifies the number of digits after the decimal point. */
										preci = original_preci;
									}
									if (exponent >= 0) {
										if ((flags & ALTERNATEFLAG) && preci == exponent + 1) {
											++preci;
										}
										digits_to_compute = preci; /* Use preci directly. */
									} else {
										/* For a negative exponent, the value is less than 1. */
										if (flags & ALTERNATEFLAG) {
											/* With #, preci specifies the number of digits after the decimal point. */
											digits_to_compute = 1 + preci + 1; /* One leading zero, preci fractional digits, and one guard digit. */
										} else {
											digits_to_compute = preci;
										}
									}
								} else {
									type -= 2; /* 'e' or 'E'. */
									digits_to_compute = preci;
								}
								if (!(flags & ALTERNATEFLAG)) {
									killZero = 1;
								}
							} else if (type == CX_f || type == CX_F) {
								if (exponent >= 0) {
									digits_to_compute = exponent + preci + 1;
								} else {
									digits_to_compute = preci + exponent + 1;
									/* Below 0 the value starts more than one place past
									 * the last digit printed, so it rounds to zero. */
									if (digits_to_compute < 0) {
										digits_to_compute = 0;
										rounds = 0;
									}
								}
							} else if (type == CX_e || type == CX_E) {
								digits_to_compute = preci + 1;
								if (digits_to_compute > MEANINGFUL_DIGITS)
									digits_to_compute = MEANINGFUL_DIGITS;
							} else {
								digits_to_compute = preci + 2;
							}
							if (digits_to_compute < 0)
								digits_to_compute = 0;
							else if (digits_to_compute > MEANINGFUL_DIGITS) {
								digits_to_compute = MEANINGFUL_DIGITS;
							}
							/* Use ld_val for digit extraction, not d.d */
							buffer[0] = CX_0;
							startPos = pos = 1;

							for (; pos <= digits_to_compute && pos < FLOAT_DIGBUF; ++pos) {
								buffer[pos] = CX_0 + __LDL_mul_10_extract(&ld_val);
							}
							/* Perform rounding */
							if (rounds && __LDL_rounds_up(&ld_val, buffer[pos - 1], exponent - (pos - 1) == tie_unit)) {
								int tpos = pos - 1;
								do { // while (0);
									while (tpos > 0) {
										if (++buffer[tpos] <= CX_9)
											break;
										buffer[tpos--] = CX_0;
									}
									/* Handle carry overflow (e.g., 9.99 -> 10.00 or 0.099 -> 0.100) */
									if (tpos == 0) {
									    startPos = 0;
									    buffer[0] = CX_1;
									    exponent++;
									    if (isg && exponent >= original_preci) {
									        /* Rounding pushed the value into scientific territory.
									         * Switch from %f/%g to %e (or F to E). */
									    	type = (type & 0x20) ? CX_e : CX_E;
									        leading = 1;
									        preci = original_preci - 1;
									    } else if (exponent > 0) {
									        ++leading;
									        ++digits_to_compute;
									    }
									} else if (exponent + preci < 0 && buffer[tpos] == CX_5 && (type == CX_f || type == CX_F)) {
										startPos = 0;
										buffer[0] = CX_1;
										exponent++; /* Exponent shifts up globally for all format paths */
									}
								} while (0); // end do
							}
							/* Set the number of integer digits; this matters only for %f. */
							if (type == CX_f || type == CX_F) {
								leading = (exponent >= 0) ? (exponent + 1) : 0;
							} else {
								leading = 1;
							}
						} else {
							/* 'a' 'A' format - pure bit operations */
							if (!(flags & HAS_PRECI))
								killZero = 1;
							buffer[0] = CX_0;
							buffer[1] = type + (CX_X - CX_A);
							buffer[2] = CX_0;
							startPos = 0;
							pos = 3;
							const TCHAR *hexdigits = (type == CX_A) ? HEX_UPPER : HEX_LOWER;
							if (is_ld) {
							    if (lu.b.exp == 0 && lu.b.mant != 0) {
							        /* Exponent field 0.  On the 68881 it has the scale of 1,
							         * 2^-16383 for the integer bit, which may be set: the
							         * mantissa is the fraction of 0x0.<mant>p-16382 as it is. */
							        exponent = -16382;
							        unsigned long long frac = lu.b.mant;
							        for (int i = 0; i < 16; i++)
							            buffer[pos++] = hexdigits[(frac >> (60 - 4 * i)) & 0xF];
							    } else {
							        unsigned long long mant = lu.b.mant & 0x7FFFFFFFFFFFFFFFULL;
							        if (lu.b.exp == 0) {
							            exponent = 0;                       /* zero */
							        } else {
							            exponent = (short)(lu.b.exp - 16383);
							            buffer[2] = CX_1;                   /* normal: leading '1' */
							            mant <<= 1;
							        }
							        for (int i = 0; i < 16; i++)
							            buffer[pos++] = hexdigits[(mant >> (60 - 4 * i)) & 0xF];
							    }
							} else {
								if (!d.b.exp) {
									/* subnormal or zero: leading digit stays '0' */
									exponent = (d.b.frac0 == 0 && d.b.frac1 == 0) ? 0 : -1022;
								} else {
									exponent = d.b.exp - 1023;
									buffer[2] = CX_1;
								}
								/* Extract 52-bit mantissa for double */
								unsigned long long mant = ((unsigned long long)d.b.frac0 << 32) | d.b.frac1;
								/* Drop implicit integer bit */
								mant &= 0xFFFFFFFFFFFFFULL;
								/* Print 13 hex digits (52 bits) */
								for (int i = 0; i < 13; i++) {
								    int digit = (mant >> (48 - 4*i)) & 0xF;
								    buffer[pos++] = hexdigits[digit];
								}
							}
							/* A precision drops digits: round them to nearest, ties
							 * to even.  A carry out of the leading digit makes a
							 * subnormal's 0 a 1, and a normal 1 the next power of
							 * two, still written with a leading 1. */
							if ((flags & HAS_PRECI) && preci < pos - 3) {
								int cut = 3 + preci, last = cut - 1, k;
								int r = HEXVAL(buffer[cut]), sticky = 0;
								for (k = cut + 1; k < pos; k++)
									sticky |= buffer[k] != CX_0;
								if (r > 8 || (r == 8 && (sticky || (HEXVAL(buffer[last]) & 1)))) {
									while (last >= 3 && buffer[last] == hexdigits[15])
										buffer[last--] = CX_0;
									if (last >= 3)
										buffer[last] = hexdigits[HEXVAL(buffer[last]) + 1];
									else if (buffer[2] == CX_0)
										buffer[2] = CX_1;
									else
										exponent++;
								}
								pos = cut;
							}
							type += CX_P - CX_A;
							leading = 3;
						}
					}
					if (preci < 0)
						preci = 1;
					/* -------- S6: Output generation -------- */
					/*
					 * Build a tiny piece list of unbounded runs (zeros / pad),
					 * anchored at outbuffer offsets, then emit outbuffer
					 * interleaved with those runs.  Only bounded content
					 * (sign, "0x", digits, CX_dot, exponent) ever goes into
					 * outbuffer, so any width or precision is safe.
					 */
					/* 1. Sign (bounded; stays in outbuffer[0]). */
					if (sign != 0) {
						TOUT(sign);
					}
					if (infnan) {
						/* Specials are tiny; just emit inline.  The 0 flag
						 * is ignored for inf/NaN, so the front pad (if any)
						 * uses spaces. */
						TOUT(infnan[0]);
						TOUT(infnan[1]);
						TOUT(infnan[2]);
						if (width > 0 && !(flags & LALIGNFLAG))
							pieces[0].c = CX_space;
					} else {
						int frac = preci;

						/* 2. Integer part. */
						if (exponent < 0 && (type == CX_f || type == CX_F)) {
							/* For small fixed-point numbers (e.g., 0.00123), print the mandatory leading '0' */
							TOUT(CX_0);
						} else {
							if (isg)
								preci -= leading;
							int rpad = exponent - leading;
							int int_start = startPos;
							while (startPos < pos && leading-- > 0) {
								if (isg && !(flags & ALTERNATEFLAG)) {
									--preci;
									if (preci < 0)
										preci = 0;
								}
								++startPos;
							}
							/* Copy the integer digit span into outbuffer. */
							for (int k = int_start; k < startPos; ++k)
								TOUT(buffer[k]);
							/* Remaining integer zeros go into a piece. */
							if (leading > 0)
								PUSH((int)(outp - outbuffer), leading, CX_0);
							if (type == CX_f || type == CX_F) {
								if (rpad > 0)
									PUSH((int)(outp - outbuffer), rpad, CX_0);
							}
						}
						/* 3. Trim trailing zeros in the digit buffer (g/G). */
						if (killZero) {
							int stop = pos - 1;
							while (stop >= startPos && buffer[stop] == CX_0) {
								stop--;
							}
							preci = stop - startPos + 1;   /* Number of significant digits. */
							if (preci < 0)
								preci = 0;
							pos = stop + 1;
						}
						/* 4. Decimal point. */
						if (preci || (flags & ALTERNATEFLAG) != 0) {
							TOUT((__decimalpoint && __decimalpoint[0]) ? __decimalpoint[0] : CX_dot);
						}
						/* limit output */
						if (pos > startPos + preci) {
							pos = startPos + preci;
						}
						/* 5. Leading fractional zeros for small %f numbers. */
						if (exponent < 0 && (type == CX_f || type == CX_F)) {
							int fractional_zeros = -exponent - 1; /* e.g., exp = -3 -> 2 zeros */
							if (fractional_zeros > frac)
								fractional_zeros = frac;
							if (fractional_zeros > 0) {
								PUSH((int)(outp - outbuffer), fractional_zeros, CX_0);
								if (!isg)
									preci -= fractional_zeros;
							}
						}
						/* 6. Significant fractional digits from the buffer. */
						{
							int nfrac = pos - startPos;
							for (int k = 0; k < nfrac; ++k)
								TOUT(buffer[startPos + k]);
							preci -= nfrac;
						}
						/* 7. Trailing zeros to satisfy precision. */
						if (preci > 0) {
							PUSH((int)(outp - outbuffer), preci, CX_0);
							preci = 0;
						}
						/* 8. Exponent. */
						if (!(type == CX_f || type == CX_F)) {
							int xout = 0;
							TCHAR t_lower = (TCHAR) (type | 0x20); /* Convert to lowercase ('e' or 'p') */
							TOUT(type);
							if (exponent < 0) {
								TOUT(CX_minus);
								exponent = -exponent;
							} else {
								TOUT(CX_plus);
							}
							/* Tenthousands digit (e.g., for long double extremes like e+4932) */
							if (exponent > 9999) {
							    int z = exponent / 10000;
							    TOUT(CX_0 + z);
							    exponent -= z * 10000;
							    xout = 1;
							}
							/* Thousands */
							if (xout || exponent > 999) {
								int z = exponent / 1000;
								TOUT(CX_0 + z);
								exponent -= z * 1000;
								xout = 1;
							}
							/* Hundreds digit */
							if (xout || exponent > 99) {
								int z = exponent / 100;
								TOUT(CX_0 + z);
								exponent -= z * 100;
								xout = 1;
							}
							/* Tens digit: Forced to print for 'e'/'E' to guarantee at least 2 digits (e+00) */
							if (xout || exponent > 9 || t_lower == CX_e) {
								int z = exponent / 10;
								TOUT(CX_0 + z);
								exponent -= z * 10;
							}
							/* Units digit (always printed) */
							TOUT(CX_0 + exponent);
						}
					}
					/* 9. Fill in the pad count.
					 *
					 * width is the requested field width.  vlen is the
					 * number of characters the value itself contributes
					 * (everything already in outbuffer, plus the runs queued
					 * as pieces -- including the reserved front pad, whose
					 * count is still 0 at this point).  padcount is the
					 * number of pad characters actually needed, clamped at 0.
					 */
					{
						int vlen = (int)(outp - outbuffer);
						int padcount;
						int pi;

						for (pi = 0; pi < npieces; ++pi)
							vlen += pieces[pi].count;

						padcount = (width > vlen) ? (width - vlen) : 0;

						if (padcount > 0) {
							if (flags & LALIGNFLAG) {
								/* Tail pad: append at the end so its
								 * startPos (== outp) is the largest. */
								PUSH((int)(outp - outbuffer), padcount, CX_space);
							} else {
								/* Front pad: the slot at index 0 was
								 * reserved.  padcount > 0 implies
								 * width > 0, and we are in the non-
								 * LALIGNFLAG branch, so the slot is
								 * guaranteed to exist. */
								pieces[0].count = padcount;
							}
						}
					}
					/* 10. Emit: interleave outbuffer with pieces. */
					{
						int len = (int)(outp - outbuffer);
						int pi = 0;
						for (int k = 0; k < len; ++k) {
							while (pi < npieces && pieces[pi].startPos == k) {
								int cnt = pieces[pi].count;
								TCHAR pc = pieces[pi].c;
								for (int j = 0; j < cnt; ++j)
									OUT(pc);
								++pi;
							}
							OUT(outbuffer[k]);
						}
						/* Pieces anchored at the end (left-align tail,
						 * or width pad when outbuffer is empty). */
						while (pi < npieces) {
							int cnt = pieces[pi].count;
							TCHAR pc = pieces[pi].c;
							for (int j = 0; j < cnt; ++j)
								OUT(pc);
							++pi;
						}
					}
#undef PUSH
					format = ptr;
					continue;
				}
			}
#endif
			case CX_pct:
				buffer2 = PRINTF_L("%");
				size2 = 1;
				preci = 0;
				break;
			case CX_n: /* at the size of the length modifier */
				if (subtype == CX_i)
					*va_arg(args, char*) = outcount;
				else if (subtype == CX_h)
					*va_arg(args, short*) = outcount;
				else if (subtype == CX_m || subtype == CX_j)
					*va_arg(args, long long*) = outcount;
				else
					*va_arg(args, long*) = outcount;
				width = preci = 0;
				break;
			default:
				if (!type)
					ptr--; /* We've gone too far - step one back */
				buffer2 = (TCHAR*) format;
				size2 = ptr - format;
				width = preci = 0;
				break;
			}
			/* An integer 0 with precision 0 has no digits, but %#o keeps
			 * its 0. Only the integers: buffer2 may hold a string of the
			 * other width, and %s leaves preci at 0. */
			if ((flags & HAS_PRECI) && !preci && size2 == 1 &&
			    (orig_type == CX_d || orig_type == CX_i || orig_type == CX_u ||
			     orig_type == CX_x || orig_type == CX_X ||
			     (orig_type == CX_o && !(flags & ALTERNATEFLAG))) &&
			    buffer2[0] == CX_0)
				size2 = 0;
			/* preci is 0 or more here */
			pad = size1 + (size2 >= (unsigned long) preci ? size2 : (unsigned long) preci); /* Calculate the number of characters */
			pad = pad >= width ? 0 : width - pad; /* and the number of resulting pad bytes */
			if (flags & ZEROPADFLAG) /* Print the sign and prefix. */
				for (i = 0; (unsigned long) i < size1; i++)
					OUT(buffer1[i]);
			if (!(flags & LALIGNFLAG)) /* Pad left */
				for (i = 0; i < pad; i++)
					OUT(flags&ZEROPADFLAG?CX_0:CX_space);
			if (!(flags & ZEROPADFLAG)) /* Print the sign when zero padding is not used. */
				for (i = 0; (unsigned long) i < size1; i++)
					OUT(buffer1[i]);
			for (i = size2; i < preci; i++) /* extend to precision */
				OUT(CX_0);
			for (i = 0; (unsigned long) i < size2; i++) /* Print the converted value. */
				OUT(other_width ? OTHER_CHAR(buffer2, i) : buffer2[i]);
			if (flags & LALIGNFLAG) /* Pad right */
				for (i = 0; i < pad; i++)
					OUT(CX_space);
			format = ptr;
		}
	}
	__STDIO_UNLOCK(stream);
	return outcount;
}

#endif // __PRINTF_IMPL_H
