#include "bases.h"

asm(
"		.globl	___umodsi3;"
"		.globl	___udivsi3;"
"		.globl	\"@__udivmodsi4\";"

/* D1.L = D0.L % D1.L unsigned */

"___umodsi3:	moveml	sp@(4:W),d0/d1;"
"		jbsr	\"@__udivmodsi4\";"
"		movel	d1,d0;"
"		rts;"

/* D0.L = D0.L / D1.L unsigned */

"___udivsi3:	moveml	sp@(4:W),d0/d1;"

/* Both.  gcc calls this one for / and %, with its arguments there.  */

"\"@__udivmodsi4\":"
"		movel	"A4(_UtilityBase)",a0;"
"		jmp	a0@(-156:W);"
);
