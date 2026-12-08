extern const char *__ctype_ptr;

int isalnum(int c)
{ return __ctype_ptr[1+c]&7; }
