extern const char *__ctype_ptr;

int isgraph(int c)
{ return __ctype_ptr[1+c]&23; }
