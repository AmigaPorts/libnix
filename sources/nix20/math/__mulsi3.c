#include "bases.h"

asm(
"		.globl	___mulsi3;"
"		.globl	\"@__mulsi3\";"

/* D0 = D0 * D1.  gcc calls @__mulsi3, with its arguments there.  */

"___mulsi3:	moveml	sp@(4),d0/d1;"
"\"@__mulsi3\":	movel	"A4(_UtilityBase)",a0;"
"		jmp	a0@(-138:W);"
);
