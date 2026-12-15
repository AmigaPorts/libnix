#include "bases.h"

asm(
"		.globl	___modsi3;"
"		.globl	___divsi3;"
"		.globl	\"@__divmodsi4\";"

/* D1.L = D0.L % D1.L signed */

"___modsi3:	moveml	sp@(4:W),d0/d1;"
"		jbsr	\"@__divmodsi4\";"
"		movel	d1,d0;"
"		rts;"

/* D0.L = D0.L / D1.L signed */

"_div:"
"_ldiv:"
"___divsi3:	moveml	sp@(4:W),d0/d1;"

/* Both.  gcc calls this one for / and %, with its arguments there.  */

"\"@__divmodsi4\":"
"		movel	"A4(_UtilityBase)",a0;"
"		jmp	a0@(-150:W);"
);
