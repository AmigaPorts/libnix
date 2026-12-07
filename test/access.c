/* access(): the protection bits decide, and a lock that someone else holds
   on the object doesn't matter.  Prints what fails; the exit code is the
   number of failures.  */

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <proto/dos.h>

#define RWX (R_OK | W_OK | X_OK)

static int failures;

static void check(int ok, const char *what)
{
  if (!ok)
    {
      printf("FAIL: %s: %s\n", what, strerror(errno));
      failures++;
    }
}

/* Is access() denied, with the errno WANT?  */
static int denied(const char *name, int mode, int want)
{
  errno = 0;
  return access(name, mode) == -1 && errno == want;
}

int main(void)
{
  FILE *f = fopen("access.tmp", "w");
  BPTR lock;

  check(f && fclose(f) == 0, "making a file");
  check(mkdir("access.dir", 0777) == 0, "making a directory");

  check(chmod("access.tmp", 0700) == 0 && access("access.tmp", RWX) == 0, "file with rwx");
  check(chmod("access.tmp", 0600) == 0 && access("access.tmp", R_OK | W_OK) == 0, "file with rw");
  check(denied("access.tmp", X_OK, EACCES), "X_OK of a file with rw");
  check(chmod("access.tmp", 0500) == 0 && access("access.tmp", R_OK | X_OK) == 0, "file with rx");
  check(denied("access.tmp", W_OK, EACCES), "W_OK of a file with rx");
  check(chmod("access.tmp", 0300) == 0 && access("access.tmp", W_OK | X_OK) == 0, "file with wx");
  check(denied("access.tmp", R_OK, EACCES), "R_OK of a file with wx");
  check(access("access.tmp", F_OK) == 0, "F_OK of a file with wx");
  check(chmod("access.dir", 0600) == 0 && access("access.dir", X_OK) == 0, "X_OK of a directory with rw");

  check(denied("access.none", F_OK, ENOENT), "F_OK of a missing file");
  check(denied("access.none", RWX, ENOENT), "RWX of a missing file");

  chmod("access.tmp", 0700);
  f = fopen("access.tmp", "r");
  check(access("access.tmp", RWX) == 0, "file open for reading");
  fclose(f);
  lock = Lock((CONST_STRPTR) "access.dir", SHARED_LOCK);
  check(access("access.dir", RWX) == 0, "locked directory");
  UnLock(lock);
  check(access("PROGDIR:", RWX) == 0, "PROGDIR:");
  check(access("T:", RWX) == 0, "T:");
  check(access("", RWX) == 0, "current directory");

  check(unlink("access.tmp") == 0 && rmdir("access.dir") == 0, "cleaning up");
  return failures;
}
