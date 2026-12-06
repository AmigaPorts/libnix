/* mkstemp(), mkdtemp() and access(), as binutils uses them to change a file
   in place: with a temporary file open for writing, a directory made from
   the same template gets a different name.  Prints what fails; the exit code
   is the number of failures.  */

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

static int failures;

static void check(int ok, const char *what)
{
  if (!ok)
    {
      printf("FAIL: %s\n", what);
      failures++;
    }
}

int main(void)
{
  char file[] = "mktXXXXXX", dir[] = "mktXXXXXX", in[4] = "", names[26][5];
  struct stat st;
  int i, fd = mkstemp(file);

  check(fd >= 0, "mkstemp()");
  check((fcntl(fd, F_GETFL) & O_ACCMODE) == O_RDWR, "mkstemp() opens for reading and writing");
  check(write(fd, "abc", 3) == 3 && lseek(fd, 0, SEEK_SET) == 0
        && read(fd, in, 3) == 3 && strcmp(in, "abc") == 0, "reading back what was written");
  check(access(file, F_OK) == 0, "access() finds the open file");

  check(mkdtemp(dir) == dir, "mkdtemp()");
  check(strcmp(file, dir) != 0, "mkdtemp() makes a new name");
  check(stat(dir, &st) == 0 && S_ISDIR(st.st_mode), "mkdtemp() makes the directory");

  close(fd);
  check(unlink(file) == 0, "unlink()");
  check(rmdir(dir) == 0, "rmdir()");
  check(access(file, F_OK) == -1 && access(dir, F_OK) == -1, "access() of what is gone");

  for (i = 0; i < 26; i++)
    {
      strcpy(names[i], "mktX");
      check(mkdtemp(names[i]) != NULL, "mkdtemp() of 26 names");
    }
  strcpy(dir, "mktX");
  check(mkdtemp(dir) == NULL, "mkdtemp() with all names taken");
  strcpy(file, "mktX");
  check(mkstemp(file) == -1, "mkstemp() with all names taken");
  check(access("mkt", F_OK) == -1, "the template is not cut short");
  for (i = 0; i < 26; i++)
    rmdir(names[i]);

  strcpy(file, "XXXX");
  mktemp(file + 1);
  check(file[0] == 'X' && file[1] == 'A', "mktemp() of a template of only X's");
  return failures;
}
