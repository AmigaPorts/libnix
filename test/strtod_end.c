/* strtod(), strtof() and strtold() take the longest prefix that is a
   number, where scanf() fails: "1e" is 1 and "0x" is 0, an exponent or a
   hex prefix without digits is left out, "infinity" and "nan(...)" are
   read whole, and the sign of "-nan" is kept.  scanf() itself keeps C99's
   "100ergs" matching failure.  Prints what fails; the exit code is the
   number of failures.  */

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int failures;

/* X is WANT, with its sign: -0 is not 0, and any NaN is a NaN.  */
static int same(long double x, double want)
{
  return (x == want || (isnan(x) && isnan(want)))
         && !signbit(x) == !signbit(want);
}

static void report(const char *fn, const char *s, double got, int end,
                   double want, int want_end)
{
  printf("FAIL: %s(\"%s\") = %a end %d, want %a end %d\n",
         fn, s, got, end, want, want_end);
  failures++;
}

static void check(const char *s, double want, int end)
{
  char *e1, *e2, *e3;
  double d = strtod(s, &e1);
  float f = strtof(s, &e2);
  long double l = strtold(s, &e3);

  if (!same(d, want) || e1 - s != end)
    report("strtod", s, d, e1 - s, want, end);
  if (!same(f, want) || e2 - s != end)
    report("strtof", s, f, e2 - s, want, end);
  if (!same(l, want) || e3 - s != end)
    report("strtold", s, l, e3 - s, want, end);
}

/* Which of strtof(), strtod() and strtold(), as the bits 1, 2 and 4, set
   errno to ERANGE.  */
static void check_range(const char *s, int want)
{
  int got = 0;

  errno = 0;
  strtof(s, NULL);
  got |= errno == ERANGE ? 1 : 0;
  errno = 0;
  strtod(s, NULL);
  got |= errno == ERANGE ? 2 : 0;
  errno = 0;
  strtold(s, NULL);
  got |= errno == ERANGE ? 4 : 0;
  if (got != want)
    {
      printf("FAIL: ERANGE of \"%s\": %d, want %d\n", s, got, want);
      failures++;
    }
}

int main(void)
{
  double d = -1;
  float f = -1;
  char word[8] = "";

  check("1e", 1.0, 1);
  check("1e+", 1.0, 1);
  check("1e-x", 1.0, 1);
  check("1.5e-x", 1.5, 3);
  check("-.5e", -0.5, 3);
  check("1e+5x", 1e5, 4);
  check(" +1e+5x", 1e5, 6);
  check("+.25e1", 2.5, 6);
  check("  \t-3.25e2z", -325.0, 10);
  check("0x", 0.0, 1);
  check("0X.", 0.0, 1);
  check("0xg", 0.0, 1);
  check("-0x", -0.0, 2);
  check("0x1p", 1.0, 3);
  check("  +0x1p+", 1.0, 6);
  check("0x1P-2", 0.25, 6);
  check("0x.8p1", 1.0, 6);
  check("5.", 5.0, 2);
  check(".", 0.0, 0);
  check(".e1", 0.0, 0);
  check("- 1", 0.0, 0);
  check("e5", 0.0, 0);
  check("", 0.0, 0);
  check("inf", INFINITY, 3);
  check("-INF", -INFINITY, 4);
  check("\t+inf ", INFINITY, 5);
  check("Inf", INFINITY, 3);
  check("+InFiNiTy", INFINITY, 9);
  check("infinity", INFINITY, 8);
  check("INFINITYx", INFINITY, 8);
  check("infinit", INFINITY, 3);
  check("nan", NAN, 3);
  check("-nan", -NAN, 4);
  check("NaN", NAN, 3);
  check("+NaN(x1)", NAN, 8);
  check("nan(123)", NAN, 8);
  check("nan()x", NAN, 5);
  check("nan(", NAN, 3);
  check("nan(1 2)", NAN, 3);

  check_range("0", 0);
  check_range("0e99999", 0);
  check_range("1e30", 0);
  check_range("inf", 0);
  check_range("nan", 0);
  check_range("3.4028235e38", 0);
  check_range("3.4028236e38", 1);
  check_range("1e-46", 1);
  check_range("-1e39", 1);
  check_range("1.7976931348623157e308", 1);
  check_range("1.7976931348623159e308", 3);
  check_range("0x1p1024", 3);
  check_range("2e-324", 3);
  check_range("1e5000", 7);
  check_range("1e-5000", 7);

  if (atof("1e+") != 1.0 || atof("  -2.5e") != -2.5)
    {
      printf("FAIL: atof() of an incomplete exponent\n");
      failures++;
    }
  if (sscanf("100ergs", "%f%7s", &f, word) != 0)
    {
      printf("FAIL: sscanf(\"100ergs\", \"%%f%%s\") converted %a '%s'\n", (double) f, word);
      failures++;
    }
  if (sscanf("1e", "%lf", &d) != 0)
    {
      printf("FAIL: sscanf(\"1e\", \"%%lf\") converted %a\n", d);
      failures++;
    }
  return failures;
}
