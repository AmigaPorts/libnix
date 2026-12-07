#ifndef LIBNIX_AMIGAPATH_H
#define LIBNIX_AMIGAPATH_H

#include <string.h>

/* Rewrite Unix path syntax for AmigaDOS, see sources/nix/extra/__amigapath.c.
   Returns path itself when nothing needs rewriting, else the result written
   to buf, which must hold strlen(path) + 5 bytes.  */
char *__amigapath_into(const char *path, char *buf);

/* The same for the command name that starts a command line, see
   sources/nix/extra/__amigacommand.c.  Returns command itself when nothing
   needs rewriting, else a copy to free(), or NULL when out of memory.  */
char *__amigacommand_dup(const char *command);

/* Write s to p in double quotes, see sources/nix/extra/__amigaquote.c.  */
char *__amigaquote(char *p, const char *s);

#ifdef IXPATHS
/* Convert into the caller's stack frame: reentrant, and the result lives as
   long as the caller, so it can be handed to dos.library or to another
   converting call such as chmod() after mkdir().  */
#define __amigapath(path) \
  ({ const char *__ap_in = (path); \
     __amigapath_into(__ap_in, (char *)__builtin_alloca(strlen(__ap_in) + 5)); })
#define __amigacommand(command) __amigacommand_dup(command)
#else
/* Without IXPATHS, paths go to AmigaDOS unchanged.  */
#define __amigapath(path) (path)
#define __amigacommand(command) ((char *)(command))
#endif

#endif
