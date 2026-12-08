extern const char *__ctype_ptr;

int ispunct(int c)
{ return __ctype_ptr[1+c]&16; }
