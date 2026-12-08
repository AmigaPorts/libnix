extern const char *__ctype_ptr;

int isxdigit(int c)
{ return __ctype_ptr[1+c]&68; }
