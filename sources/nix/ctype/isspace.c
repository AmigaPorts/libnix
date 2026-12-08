extern const char *__ctype_ptr;

int isspace(int c)
{ return __ctype_ptr[1+c]&8; }
