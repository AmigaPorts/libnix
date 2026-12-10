#define _GNU_SOURCE /* for the declaration of sincosf */
#include <math.h>

#ifdef __HAVE_68881__

/* fsincos, with the results of fsin and fcos.  */
void sincosf(float x, float *sinx, float *cosx)
{
  float s, c;

  __asm__ ("fsincos%.x %2,%1:%0" : "=f" (s), "=f" (c) : "f" (x));
  *sinx = s;
  *cosx = c;
}

#else

#include <proto/mathieeesingtrans.h>
#include "math_errno.h"

/* In single precision, as sinf() and cosf().  */
void sincosf(float x, float *sinx, float *cosx)
{
  if (__math_special_float(x))
    *sinx = *cosx = __math_domainf(x);
  else
    *sinx = IEEESPSincos(cosx, x);
}

#endif
