#include <stdlib.h>
#include "strtod_scan.h"

double strtod(const char *nptr, char **endptr) {
	double a = 0.0;
	int neg;
	const char *end = __strtod_scan(nptr, "lf", &a, &neg);

	if (endptr)
		*endptr = (char*) end;

	return neg ? -a : a;
}
