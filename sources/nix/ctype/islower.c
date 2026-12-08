extern const char *__ctype_ptr;

int islower(int c)
{ return __ctype_ptr[1+c]&2; }
