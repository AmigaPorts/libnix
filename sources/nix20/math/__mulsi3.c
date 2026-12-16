#include "bases.h"

/* What gcc calls for a multiply, with the operands in d0 and d1.  */

asm(
"		.globl	\"@__mulsi3\";"

"\"@__mulsi3\":"
"		movel	"A4(_UtilityBase)",a0;"
"		jmp	a0@(-138:W);"
);
