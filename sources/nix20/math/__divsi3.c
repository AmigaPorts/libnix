#include "bases.h"

/* What gcc calls for a signed / or %, with the operands in d0 and d1: the
   quotient is returned in d0 and the remainder in d1.  */

asm(
"		.globl	\"@__divmodsi4\";"

"\"@__divmodsi4\":"
"		movel	"A4(_UtilityBase)",a0;"
"		jmp	a0@(-150:W);"
);
