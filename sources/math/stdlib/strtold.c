#include <stdlib.h>
#include "strtod_scan.h"

long double strtold(const char *nptr, char **endptr) {
	long double a = 0.0L;
	int neg;
	const char *end = __strtod_scan(nptr, "Lf", &a, &neg);

	if (endptr)
		*endptr = (char*) end;

	return neg ? -a : a;
}
