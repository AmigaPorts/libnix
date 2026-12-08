extern const char *__ctype_ptr;

int isalpha(int c)
{ return __ctype_ptr[1+c]&3; }
