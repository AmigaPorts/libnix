#define _GNU_SOURCE /* for the declaration of sincos */
#include <math.h>

/* In double, as sinl() and cosl().  */
void sincosl(long double x, long double *sinx, long double *cosx)
{
  double s, c;

  sincos(x, &s, &c);
  *sinx = s;
  *cosx = c;
}
