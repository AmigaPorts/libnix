#include <stdlib.h>
#include "strtod_scan.h"

float strtof(const char *nptr, char **endptr) {
	float a = 0.0f;
	int neg;
	const char *end = __strtod_scan(nptr, "f", &a, &neg);

	if (endptr)
		*endptr = (char*) end;

	return neg ? -a : a;
}
