extern const char *__ctype_ptr;

int toupper(int c)
{ return __ctype_ptr[1+c]&2?c+'A'-'a':c; }
