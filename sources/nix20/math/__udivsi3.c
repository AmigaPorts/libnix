#include "bases.h"

/* What gcc calls for an unsigned / or %, with the operands in d0 and d1: the
   quotient is returned in d0 and the remainder in d1.  */

asm(
"		.globl	\"@__udivmodsi4\";"

"\"@__udivmodsi4\":"
"		movel	"A4(_UtilityBase)",a0;"
"		jmp	a0@(-156:W);"
);
