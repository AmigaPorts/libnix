extern const char *__ctype_ptr;

int isupper(int c)
{ return __ctype_ptr[1+c]&1; }
