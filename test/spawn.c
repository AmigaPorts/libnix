/* posix_spawn(), posix_spawnp() and waitpid(), on AmigaOS or under volamos,
   from its own directory.  It starts itself as the child, which the first
   argument tells what to do: see child().  Prints what fails; the exit code is
   the number of failures.  */

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include <dos/dostags.h>
#include <proto/dos.h>
#include <proto/exec.h>

#define FILE1 "spawn.tmp1"
#define FILE2 "spawn.tmp2"
#define FILE3 "spawn.tmp3"

static int failures;

static void check(int ok, const char *what)
{
  if (!ok)
    {
      printf("FAIL: %s\n", what);
      fflush(stdout);
      failures++;
    }
}

static int child(int argc, char **argv)
{
  char buf[100];
  int i, n;

  if (!strcmp(argv[1], "--exit"))
    return atoi(argv[2]);
  if (!strcmp(argv[1], "--args"))
    for (i = 2; i < argc; i++)
      printf("[%s]", argv[i]);
  if (!strcmp(argv[1], "--env"))
    for (i = 2; i < argc; i++)
      printf("[%s]", getenv(argv[i]) ? getenv(argv[i]) : "unset");
  if (!strcmp(argv[1], "--outerr"))
    {
      printf("out");
      fflush(stdout);
      fprintf(stderr, "err");
    }
  if (!strcmp(argv[1], "--cat"))
    while ((n = read(0, buf, sizeof(buf))) > 0)
      write(1, buf, n);
  if (!strcmp(argv[1], "--lines"))
    for (i = 0; i < atoi(argv[2]); i++)
      printf("line %d\n", i);
  if (!strcmp(argv[1], "--progdir"))
    {
      BPTR lock = Lock((CONST_STRPTR) "PROGDIR:spawn", SHARED_LOCK);

      UnLock(lock);
      return lock ? 0 : 1;
    }
  if (!strcmp(argv[1], "--module"))
    {
      /* a program that detaches takes along cli_Module: is it our code? */
      ULONG *seg = BADDR(Cli()->cli_Module);

      while (seg && ((ULONG) child < (ULONG) seg || (ULONG) child >= (ULONG) seg + seg[-1]))
        seg = BADDR(seg[0]);
      return seg ? 0 : 1;
    }
  if (!strcmp(argv[1], "--puts"))
    PutStr((CONST_STRPTR) "text in a buffer of dos.library\n");
  if (!strcmp(argv[1], "--noerr"))
    return ((struct Process *) FindTask(NULL))->pr_CES ? 0 : 1;
  if (!strcmp(argv[1], "--readargs"))
    {
      /* the arguments as AmigaOS's own commands read them, after a delay */
      LONG arg[3] = { 0, 0, 0 };
      struct RDArgs *args;

      Delay(atoi(argv[2]));
      args = ReadArgs((CONST_STRPTR) "MODE,DELAY,TEXT", arg, NULL);
      printf("[%s]", arg[2] ? (char *) arg[2] : "none");
      FreeArgs(args);
    }
  if (!strcmp(argv[1], "--break"))
    {
      /* up to 10 seconds for Ctrl-C */
      for (i = 0; i < 100; i++)
        {
          if (SetSignal(0, SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C)
            return 42;
          Delay(5);
        }
      return 1;
    }
  return 0;
}

/* What is in the file NAME.  */
static const char *contents(const char *name)
{
  static char buf[1000];
  FILE *f = fopen(name, "r");

  buf[f ? fread(buf, 1, sizeof(buf) - 1, f) : 0] = '\0';
  if (f)
    fclose(f);
  return buf;
}

static void make(const char *name, const char *text)
{
  FILE *f = fopen(name, "w");

  fputs(text, f);
  fclose(f);
}

/* Starts spawn with ARGS; returns its pid, or -1.  */
static pid_t start(posix_spawn_file_actions_t *actions, char *args[])
{
  pid_t pid;
  int err = posix_spawn(&pid, "spawn", actions, NULL, args, environ);

  if (err)
    printf("FAIL: posix_spawn() of %s: %s\n", args[1], strerror(err));
  return err ? -1 : pid;
}

/* The exit code of child PID, or -1.  */
static int result(pid_t pid)
{
  int status;

  if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status))
    return -1;
  return WEXITSTATUS(status);
}

#define ARGS(...) ((char *[]){ "spawn", __VA_ARGS__, NULL })

/* Another task that waits for the child WAIT_PID.  */
static volatile pid_t wait_pid;
static volatile int wait_result;

#ifdef __baserel__
__saveds
#endif
static void waiter(void)
{
  wait_result = waitpid(wait_pid, NULL, 0) == wait_pid ? 1 : -1;
}

int main(int argc, char **argv)
{
  posix_spawn_file_actions_t fa;
  pid_t pid, pid2;
  int fd, fds[2], status;
  char buf[100];

  if (argc > 1)
    return child(argc, argv);

  /* the exit code */
  status = result(start(NULL, ARGS("--exit", "0")));
  if (status == 127)
    {
      printf("SKIP: no NP_Cli\n");
      return 0;
    }
  check(status == 0, "exit code 0");
  check(result(start(NULL, ARGS("--exit", "7"))) == 7, "exit code 7");
  check(result(start(NULL, ARGS("--exit", "255"))) == 255, "exit code 255");
  check(result(start(NULL, ARGS("--exit", "-1"))) == 255, "exit code -1");
  pid = start(NULL, ARGS("--exit", "3"));
  check(wait(&status) == pid && WEXITSTATUS(status) == 3, "wait()");

  /* errors */
  errno = 0;
  check(wait(NULL) == -1 && errno == ECHILD, "wait() without a child");
  check(waitpid(pid, NULL, 0) == -1, "waitpid() of a child twice");
  check(posix_spawn(&pid, "spawn.none", NULL, NULL, ARGS("x"), environ) == ENOENT, "missing program");
  check(posix_spawnp(&pid, "spawn.none", NULL, NULL, ARGS("x"), environ) == ENOENT, "missing program, with search");
  make(FILE1, "not a program\n");
  check(posix_spawn(&pid, FILE1, NULL, NULL, ARGS("x"), environ) == ENOEXEC, "not a program");
  check(wait(NULL) == -1, "no child after an error");

  /* paths */
  check(posix_spawnp(&pid, "spawn", NULL, NULL, ARGS("--exit", "4"), environ) == 0 && result(pid) == 4, "posix_spawnp()");
  check(posix_spawn(&pid, "./spawn", NULL, NULL, ARGS("--exit", "5"), environ) == 0 && result(pid) == 5, "Unix path");
  check(result(start(NULL, ARGS("--progdir"))) == 0, "PROGDIR:");
  check(result(start(NULL, ARGS("--module"))) == 0, "cli_Module");

  /* stdout, and the arguments */
  posix_spawn_file_actions_init(&fa);
  posix_spawn_file_actions_addopen(&fa, 1, FILE1, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  check(result(start(&fa, ARGS("--args", "a", "b c", "", "say \"hi\"", "*x*", "n=1", ">y", "a;b"))) == 0, "arguments");
  check(!strcmp(contents(FILE1), "[a][b c][][say \"hi\"][*x*][n=1][>y][a;b]"), contents(FILE1));

  /* the environment */
  setenv("SPAWN_A", "1", 1);
  check(result(start(&fa, ARGS("--env", "SPAWN_A", "SPAWN_B"))) == 0, "our environment");
  check(!strcmp(contents(FILE1), "[1][unset]"), contents(FILE1));
  {
    char *env[] = { "SPAWN_B=two = 2", NULL };

    check(posix_spawn(&pid, "spawn", &fa, NULL, ARGS("--env", "SPAWN_A", "SPAWN_B"), env) == 0
          && result(pid) == 0, "another environment");
    check(!strcmp(contents(FILE1), "[unset][two = 2]"), contents(FILE1));

    /* the same, as ours */
    char **old = environ;

    environ = env;
    check(result(start(&fa, ARGS("--env", "SPAWN_A", "SPAWN_B"))) == 0, "replaced environ");
    check(!strcmp(contents(FILE1), "[unset][two = 2]"), contents(FILE1));
    environ = old;
  }
  check(!strcmp(getenv("SPAWN_A"), "1") && !getenv("SPAWN_B"), "our environment afterwards");

  /* stdout and stderr to one file, and each to its own */
  posix_spawn_file_actions_adddup2(&fa, 1, 2);
  check(result(start(&fa, ARGS("--outerr"))) == 0, "stdout and stderr");
  check(!strcmp(contents(FILE1), "outerr"), contents(FILE1));
  posix_spawn_file_actions_addopen(&fa, 2, FILE2, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  check(result(start(&fa, ARGS("--outerr"))) == 0, "stdout, and stderr apart");
  check(!strcmp(contents(FILE1), "out"), contents(FILE1));
  check(!strcmp(contents(FILE2), "err"), contents(FILE2));
  posix_spawn_file_actions_addclose(&fa, 2);
  check(result(start(&fa, ARGS("--noerr"))) == 0, "no stderr");

  /* the child's buffers are freed */
  {
    ULONG before = 0;
    int i;

    for (i = 0; i < 30; i++)
      {
        if (i == 10)
          {
            Delay(10);
            before = AvailMem(MEMF_ANY);
          }
        start(&fa, ARGS("--puts"));
        wait(NULL);
      }
    Delay(10);
    check(AvailMem(MEMF_ANY) + 2000 > before, "memory leak");
  }
  posix_spawn_file_actions_destroy(&fa);

  /* our own descriptors: still open afterwards, and closed while it runs */
  posix_spawn_file_actions_init(&fa);
  fd = open(FILE1, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  write(fd, "1", 1);
  posix_spawn_file_actions_adddup2(&fa, fd, 1);
  check(result(start(&fa, ARGS("--args", "x"))) == 0, "descriptor of ours");
  check(write(fd, "2", 1) == 1, "still open");
  pid = start(&fa, ARGS("--args", "y"));
  pid2 = start(&fa, ARGS("--args", "y"));
  check(close(fd) == 0, "closing it while two children use it");
  check(result(pid) == 0 && result(pid2) == 0, "the two children");
  check(!strcmp(contents(FILE1), "1[x]2[y][y]"), contents(FILE1));
  check(unlink(FILE1) == 0, "nothing has it open");
  check(posix_spawn(&pid, "spawn", &fa, NULL, ARGS("--exit", "0"), environ) == EBADF, "closed descriptor");
  posix_spawn_file_actions_destroy(&fa);
  posix_spawn_file_actions_init(&fa);
  posix_spawn_file_actions_addopen(&fa, 5, FILE1, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  posix_spawn_file_actions_addclose(&fa, 5);
  posix_spawn_file_actions_adddup2(&fa, 5, 1);
  check(posix_spawn(&pid, "spawn", &fa, NULL, ARGS("--exit", "0"), environ) == EBADF, "descriptor closed by an action");
  posix_spawn_file_actions_destroy(&fa);

  /* appending, to a file that an action opens and to a descriptor of ours */
  make(FILE1, "1");
  posix_spawn_file_actions_init(&fa);
  posix_spawn_file_actions_addopen(&fa, 1, FILE1, O_WRONLY | O_APPEND, 0);
  check(result(start(&fa, ARGS("--args", "x"))) == 0, "appending");
  check(!strcmp(contents(FILE1), "1[x]"), contents(FILE1));
  posix_spawn_file_actions_destroy(&fa);
  posix_spawn_file_actions_init(&fa);
  fd = open(FILE1, O_WRONLY | O_APPEND);
  posix_spawn_file_actions_adddup2(&fa, fd, 1);
  check(result(start(&fa, ARGS("--args", "y"))) == 0, "appending to a descriptor of ours");
  close(fd);
  check(!strcmp(contents(FILE1), "1[x][y]"), contents(FILE1));
  posix_spawn_file_actions_destroy(&fa);

  /* stdin */
  make(FILE2, "hello\n");
  posix_spawn_file_actions_init(&fa);
  posix_spawn_file_actions_addopen(&fa, 0, FILE2, O_RDONLY, 0);
  posix_spawn_file_actions_addopen(&fa, 1, FILE1, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  check(result(start(&fa, ARGS("--cat"))) == 0, "stdin");
  check(!strcmp(contents(FILE1), "hello\n"), contents(FILE1));
  check(result(start(&fa, ARGS("--readargs", "0", "?"))) == 0, "? as an argument");
  check(!strcmp(contents(FILE1), "[?]"), contents(FILE1));
  posix_spawn_file_actions_addclose(&fa, 0);
  check(result(start(&fa, ARGS("--cat"))) == 0, "no stdin");
  check(!strcmp(contents(FILE1), ""), contents(FILE1));
  posix_spawn_file_actions_destroy(&fa);

  /* two at once, with the same stdin */
  fd = open(FILE2, O_RDONLY);
  posix_spawn_file_actions_init(&fa);
  posix_spawn_file_actions_adddup2(&fa, fd, 0);
  posix_spawn_file_actions_addopen(&fa, 1, FILE1, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  pid = start(&fa, ARGS("--readargs", "50", "first"));
  posix_spawn_file_actions_addopen(&fa, 1, FILE3, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  pid2 = start(&fa, ARGS("--readargs", "100", "second"));
  posix_spawn_file_actions_destroy(&fa);
  check(result(pid) == 0 && result(pid2) == 0, "two children with the same stdin");
  check(!strcmp(contents(FILE1), "[first]"), contents(FILE1));
  check(!strcmp(contents(FILE3), "[second]"), contents(FILE3));
  check(read(fd, buf, sizeof(buf)) == 6, "reading stdin after them");
  close(fd);

  /* while it runs */
  pid = start(NULL, ARGS("--break"));
  check(waitpid(pid, NULL, WNOHANG) == 0, "WNOHANG");
  pid2 = start(NULL, ARGS("--exit", "9"));
  check(result(pid2) == 9, "waitpid() of the second child");
  check(kill(pid, SIGTERM) == 0 && result(pid) == 42, "kill()");
  pid = start(NULL, ARGS("--break"));
  Signal(FindTask(NULL), SIGBREAKF_CTRL_C);
  check(result(pid) == 42, "Ctrl-C in waitpid()");
  check(SetSignal(0, SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C, "Ctrl-C after waitpid()");

  /* while another task waits for one of the children */
  wait_pid = pid = start(NULL, ARGS("--break"));
  if (CreateNewProcTags(NP_Entry, (ULONG) waiter, NP_StackSize, 8192, TAG_END))
    {
      int i;

      Delay(25);
      pid2 = start(NULL, ARGS("--exit", "0"));
      check(wait(NULL) == pid2, "wait() while a task waits for another child");
      kill(pid, SIGTERM);
      for (i = 0; i < 50 && !wait_result; i++)
        Delay(5);
      check(wait_result == 1, "waitpid() in another task");
      Delay(25);
    }

  /* from a pipe, more than it holds */
  if (pipe(fds) == 0)
    {
      FILE *f;
      int n = 0;

      posix_spawn_file_actions_init(&fa);
      posix_spawn_file_actions_adddup2(&fa, fds[1], 1);
      posix_spawn_file_actions_addclose(&fa, fds[1]);
      pid = start(&fa, ARGS("--lines", "2000"));
      posix_spawn_file_actions_destroy(&fa);
      close(fds[1]);
      f = fdopen(fds[0], "r");
      while (fgets(buf, sizeof(buf), f))
        n++;
      fclose(f);
      check(n == 2000, "2000 lines from a pipe");
      check(result(pid) == 0, "child that writes to a pipe");
    }
  else
    check(0, "pipe()");

  /* from one child to another */
  if (pipe(fds) == 0)
    {
      posix_spawn_file_actions_init(&fa);
      posix_spawn_file_actions_adddup2(&fa, fds[1], 1);
      pid = start(&fa, ARGS("--args", "piped"));
      close(fds[1]);
      posix_spawn_file_actions_destroy(&fa);
      posix_spawn_file_actions_init(&fa);
      posix_spawn_file_actions_adddup2(&fa, fds[0], 0);
      posix_spawn_file_actions_addopen(&fa, 1, FILE1, O_WRONLY | O_CREAT | O_TRUNC, 0666);
      pid2 = start(&fa, ARGS("--cat"));
      close(fds[0]);
      posix_spawn_file_actions_destroy(&fa);
      check(result(pid) == 0 && result(pid2) == 0, "two children and a pipe");
      check(!strcmp(contents(FILE1), "[piped]"), contents(FILE1));
    }

  unlink(FILE1);
  unlink(FILE2);
  unlink(FILE3);

  /* exit() has to wait for these, and to close the pipe that one reads */
  start(NULL, ARGS("--lines", "0"));
  if (pipe(fds) == 0)
    {
      posix_spawn_file_actions_init(&fa);
      posix_spawn_file_actions_adddup2(&fa, fds[0], 0);
      start(&fa, ARGS("--cat"));
      close(fds[0]);
      posix_spawn_file_actions_destroy(&fa);
    }
  return failures;
}
