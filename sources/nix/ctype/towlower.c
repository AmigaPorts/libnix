#include <wctype.h>

extern const char *__ctype_ptr;

/* The table has the 256 Latin-1 characters; the others have no case.  */
wint_t towlower(wint_t c)
{
	return c < (wint_t) 0x100 && __ctype_ptr[1 + c] & 1 ? c + L'a' - L'A' : c;
}
