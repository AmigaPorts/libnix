extern const char *__ctype_ptr;

int tolower(int c)
{ return __ctype_ptr[1+c]&1?c+'a'-'A':c; }
