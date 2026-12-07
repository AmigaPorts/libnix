#include "amigapath.h"

/* Writes S at P in double quotes, as the shell and ReadArgs() read it, and
   returns the end.  Takes up to 2 * strlen(S) + 2 bytes.  */
char *__amigaquote(char *p, const char *s)
{
  *p++ = '"';
  for (; *s; s++)
  {
    if (*s == '"' || *s == '*')
      *p++ = '*';
    *p++ = *s;
  }
  *p++ = '"';
  return p;
}
