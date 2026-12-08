extern const char *__ctype_ptr;

int iscntrl(int c)
{ return __ctype_ptr[1+c]&32; }
