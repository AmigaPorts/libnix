/* Shared libraries built with init_shared.c (shared_init_lib.c): one whose
   init function calls exit() fails to open, and leaves the task's
   tc_TrapData as it was, one whose exit function calls exit() opens and
   closes, and a plain one opens again after both.

   The released volamos doesn't call the Close of a library whose Open
   returned a base of its own, so what the close does, the exit functions
   that run and tc_TrapData after it, can only be checked once a release has
   sidick/volamos#478.  */

#include <stdio.h>
#include <string.h>
#include <proto/exec.h>

static int check(const char *name, int opens)
{
	struct Task *task = FindTask(NULL);
	APTR trapdata = task->tc_TrapData;
	/* the version the Makefile gives with -ulibVersionMajor */
	struct Library *lib = OpenLibrary((CONST_STRPTR)name, 1);
	size_t base = strlen(name) - strlen(".library");
	int failed = 0;

	if (lib) {
		/* "<name without .library> 1.0 (<date>)" */
		const char *id = (const char *)lib->lib_IdString;

		if (lib->lib_Revision != 0 || strncmp(id, name, base) || strncmp(id + base, " 1.0 (", 6)) {
			printf("%s: version %d.%d, id string \"%s\"\n", name, lib->lib_Version,
			       lib->lib_Revision, id);
			failed = 1;
		}
		CloseLibrary(lib);
	}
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
