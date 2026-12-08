extern const char *__ctype_ptr;

int towlower(int c)
{ return __ctype_ptr[1+c]&1?c+L'a'-L'A':c; }
