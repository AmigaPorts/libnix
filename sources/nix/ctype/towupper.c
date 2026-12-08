extern const char *__ctype_ptr;

int towupper(int c)
{ return __ctype_ptr[1+c]&2?c+L'A'-L'a':c; }
