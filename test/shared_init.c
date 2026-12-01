/* Shared libraries built with init_shared.c (shared_init_lib.c): one whose
   init function calls exit() fails to open, and leaves the task's
   tc_TrapData as it was, one whose exit function calls exit() opens and
   closes, and a plain one opens again after both.

   The released volamos doesn't call the Close of a library whose Open
   returned a base of its own, so what the close does, the exit functions
   that run and tc_TrapData after it, can only be checked once a release has
   sidick/volamos#478.  */

#include <stdio.h>
#include <proto/exec.h>

static int check(const char *name, int opens)
{
	struct Task *task = FindTask(NULL);
	APTR trapdata = task->tc_TrapData;
	struct Library *lib = OpenLibrary((CONST_STRPTR)name, 0);
	int failed = 0;

	if (lib)
		CloseLibrary(lib);
	if ((lib != NULL) != opens) {
		printf("%s: %s\n", name, lib ? "opened" : "didn't open");
		failed = 1;
	}
	if (!lib && task->tc_TrapData != trapdata) {
		printf("%s: tc_TrapData %p, was %p\n", name, task->tc_TrapData, trapdata);
		failed = 1;
	}
	return failed;
}

int main(void)
{
	int failed = check("shared_init_ok.library", 1);

	failed += check("shared_init_initexit.library", 0);
	failed += check("shared_init_exitexit.library", 1);
	failed += check("shared_init_ok.library", 1);
	return failed != 0;
}
