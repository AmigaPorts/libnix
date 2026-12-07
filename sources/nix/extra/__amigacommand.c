#include <stdlib.h>
#include <string.h>
#include "amigapath.h"

/* Rewrite the command name that starts a command line, which may be in double
   quotes, as __amigapath_into() rewrites a path.  The arguments and
   redirections stay as they are: an argument may not be a path, and a command
   built with libnix rewrites the paths it opens itself.

   AmigaDOS has no name for the current directory, so "./foo" becomes "foo",
   which the shell also looks for among its own commands and in its path.  */
char *__amigacommand_dup(const char *command)
{
  const char *name = command + strspn(command, " \t\n");
  size_t len = *name == '"' ? strcspn(++name, "\"") : strcspn(name, " \t\n");
  size_t start = name - command;
  const char *rest = name + len;
  char word[len + 1], buf[len + 5];
  char *path, *line;

  memcpy(word, name, len);
  word[len] = '\0';
  path = __amigapath_into(word, buf);

  /* "." has no name left, and the first argument would become the command */
  if (path == word || *path == '\0')
    return (char *)command;

  line = malloc(start + strlen(path) + strlen(rest) + 1);
  if (line)
  {
    memcpy(line, command, start);
    strcpy(line + start, path);
    strcat(line + start, rest);
  }
  return line;
}
