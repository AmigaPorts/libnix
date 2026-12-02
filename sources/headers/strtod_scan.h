#ifndef _STRTOD_SCAN_H
#define _STRTOD_SCAN_H

/* strtod(), strtof() and strtold() but for the type: reads the value of the
   subject sequence at NPTR, without its sign, with sscanf() and CONV ("lf",
   "f" or "Lf") into VAL, and sets *NEG if the sign is a minus.  Returns the
   end of the sequence, or NPTR if there is none.  */
extern const char *__strtod_scan(const char *nptr, const char *conv, void *val, int *neg);

#endif
