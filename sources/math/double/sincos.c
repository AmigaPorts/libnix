#define _GNU_SOURCE /* for the declaration of sincos */
#include <math.h>

#ifdef __HAVE_68881__

/* fsincos, with the results of fsin and fcos.  */
void sincos(double x, double *sinx, double *cosx)
{
  double s, c;

  __asm__ ("fsincos%.x %2,%1:%0" : "=f" (s), "=f" (c) : "f" (x));
  *sinx = s;
  *cosx = c;
}

#else

#include <proto/mathieeedoubtrans.h>
#include "math_errno.h"

void sincos(double x, double *sinx, double *cosx)
{
  if (__math_special_double(x))
    *sinx = *cosx = __math_domain(x);
  else
    *sinx = IEEEDPSincos(cosx, x);
}

#endif
