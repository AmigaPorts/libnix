extern const char *__ctype_ptr;

int isprint(int c)
{ return __ctype_ptr[1+c]&151; }
