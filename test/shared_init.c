/* Shared libraries built with init_shared.c (shared_init_lib.c): one whose
   init function calls exit() fails to open, one whose exit function calls
   exit() opens and closes, and a plain one opens again after both.  */

#include <stdio.h>
#include <proto/exec.h>

static int check(const char *name, int opens)
{
	struct Library *lib = OpenLibrary((CONST_STRPTR)name, 0);

	if (lib)
		CloseLibrary(lib);
	if ((lib != NULL) == opens)
		return 0;
	printf("%s: %s\n", name, lib ? "opened" : "didn't open");
	return 1;
}

int main(void)
{
	int failed = check("shared_init_ok.library", 1);

	failed += check("shared_init_initexit.library", 0);
	failed += check("shared_init_exitexit.library", 1);
	failed += check("shared_init_ok.library", 1);
	return failed != 0;
}
