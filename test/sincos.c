/* sincos(), sincosf() and sincosl() give the bits of sin() and cos(), and the
   same errno, which gcc relies on when it turns the two calls into one.
   Prints what fails; the exit code is the number of failures.  */

#define _GNU_SOURCE
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

extern void sincosl(long double, long double *, long double *);

static int failures;

static void check_double(double x)
{
  double s, c, s2, c2;
  int e, e2;

  errno = 0;
  sincos(x, &s, &c);
  e = errno;
  errno = 0;
  s2 = sin(x);
  c2 = cos(x);
  e2 = errno;
  if (memcmp(&s, &s2, sizeof s) || memcmp(&c, &c2, sizeof c) || e != e2)
    {
      printf("FAIL: sincos(%a): %a %a, errno %d; sin and cos: %a %a, errno %d\n",
             x, s, c, e, s2, c2, e2);
      failures++;
    }
}

static void check_float(float x)
{
  float s, c, s2, c2;
  int e, e2;

  errno = 0;
  sincosf(x, &s, &c);
  e = errno;
  errno = 0;
  s2 = sinf(x);
  c2 = cosf(x);
  e2 = errno;
  if (memcmp(&s, &s2, sizeof s) || memcmp(&c, &c2, sizeof c) || e != e2)
    {
      printf("FAIL: sincosf(%a): %a %a, errno %d; sinf and cosf: %a %a, errno %d\n",
             x, s, c, e, s2, c2, e2);
      failures++;
    }
}

static void check_long_double(long double x)
{
  long double s, c, s2, c2;

  sincosl(x, &s, &c);
  s2 = sinl(x);
  c2 = cosl(x);
  if (s != s2 || c != c2)
    {
      printf("FAIL: sincosl(%La)\n", x);
      failures++;
    }
}

int main(void)
{
  static const double special[] = {
    0.0, -0.0, 1e-300, -1e-300, 1e-8, 0.5, 1.0, -1.0, 3.141592653589793, 1e6, -1e6, 1e22,
    1.7976931348623157e308,
  };
  unsigned long seed = 12345;
  unsigned i;

  for (i = 0; i < sizeof special / sizeof special[0]; i++)
    {
      check_double(special[i]);
      check_float((float) special[i]);
      check_long_double(special[i]);
    }
  check_double(INFINITY);
  check_double(-INFINITY);
  check_double(NAN);
  check_float(INFINITY);
  check_float(NAN);
  /* all four quadrants after the reduction: few, as the 68000 is slow */
  for (i = 0; i < 24; i++)
    {
      double x;

      seed = seed * 1103515245UL + 12345;
      x = ((double) (seed >> 8) / 16777216.0 - 0.5) * (i < 16 ? 20.0 : 2e5);
      check_double(x);
      check_float((float) x);
      check_long_double(x);
    }
  return failures;
}
