extern const char *__ctype_ptr;

int isdigit(int c)
{ return __ctype_ptr[1+c]&4; }
