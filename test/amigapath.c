/* Table test for the Unix-to-AmigaDOS path rewrite in
   sources/nix/extra/__amigapath.c, and of command names in
   sources/nix/extra/__amigacommand.c, built and run on the build machine
   with the host compiler: the rewrite is plain string handling and needs
   nothing from AmigaOS.  The constructor macro is stubbed out by the local
   stabs.h.  Run with "make -C test" or through .github/workflows/test.yml.  */

#include <stdio.h>
#include <string.h>

#include "../sources/nix/extra/__amigapath.c"
#include "../sources/nix/extra/__amigacommand.c"

static int fails;

static void check_result(const char *in, const char *got, const char *want)
{
  int ok = got && strcmp(got, want) == 0;

  printf("%s %-60s -> %s\n", ok ? "ok  " : "FAIL", in, got ? got : "(NULL)");
  if (!ok)
    {
      printf("     want %s\n", want);
      fails++;
    }
}

static void check(const char *in, const char *want)
{
  char buf[256];

  check_result(in, __amigapath_into(in, buf), want);
}

static void check_command(const char *in, const char *want)
{
  char *got = __amigacommand_dup(in);

  check_result(in, got, want);
  if (got != in)
    free(got);
}

/* a path without dot components must come back as the same pointer,
   without a copy */
static void check_untouched(const char *in)
{
  char buf[256];
  const char *got = __amigapath_into(in, buf);
  int ok = got == in;

  printf("%s %-60s -> %s\n", ok ? "ok  " : "FAIL", in,
         ok ? "(untouched)" : "(copied)");
  if (!ok)
    fails++;
}

int main(void)
{
  puts("default (NOIXPATHS unset): only . and .. are rewritten");
  check("Work:m68k-amigaos-gcc-16.2/bin/../lib/gcc/m68k-amigaos/16.2.0b/../../../../m68k-amigaos/lib/../libnix/include",
        "Work:m68k-amigaos-gcc-16.2/bin//lib/gcc/m68k-amigaos/16.2.0b/////m68k-amigaos/lib//libnix/include");
  check("a/../b", "a//b");
  check("a/./b", "a/b");
  check("./foo", "foo");
  check("a/..", "a//");
  check("..", "/");
  check("../foo", "/foo");
  check("../../foo", "//foo");
  check("Work:./foo", "Work:foo");
  check("Work:../foo", "Work:/foo");
  check("a/..foo/.hidden", "a/..foo/.hidden");
  /* native spellings pass through, and without copying */
  check_untouched("Work:a//b");
  check_untouched("/parent/file");
  check_untouched("T:cc1234.s");
  check_untouched("");

  puts("commands: only the name is rewritten");
  check_command("./foo", "foo");
  check_command("../foo a/../b", "/foo a/../b");
  check_command(" a/../foo\tx", " a//foo\tx");
  check_command("\n./foo", "\nfoo");
  check_command("./foo >../out", "foo >../out");
  check_command("a/../foo\nb/../bar", "a//foo\nb/../bar");
  check_command("\"a b/../foo\" \"c/../d\"", "\"a b//foo\" \"c/../d\"");
  check_command("\"a b/../foo", "\"a b//foo");
  check_command("foo ./bar", "foo ./bar");
  /* no name left: the first argument must not become the command */
  check_command(". foo", ". foo");
  check_command("", "");

  __pathconv = 1;
  puts("NOIXPATHS=1: slashes collapse and /vol/path becomes vol:path");
  /* Unix "//" is one separator, then ".." is the AmigaDOS parent step */
  check("/Work/foo//bar/../baz", "Work:foo/bar//baz");
  check("/Work/foo", "Work:foo");
  check("/", "SYS:");
  check("//", "SYS:");
  check("a//b", "a/b");
  /* a relative parent path must not turn into a volume */
  check("../foo", "/foo");
  check("../../foo", "//foo");
  check_command("/Work/foo /Work/bar", "Work:foo /Work/bar");

  printf("%d failures\n", fails);
  return fails != 0;
}
