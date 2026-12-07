/* system(), execv() and popen() of a command named by a Unix path, on AmigaOS
   or under volamos, from its own directory.  It starts itself as the command,
   which returns the number of its arguments.  Prints what fails; the exit code
   is the number of failures.  */

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static int failures;

static void check(const char *function, const char *name, int rc, int want)
{
	if (rc != want) {
		printf("FAIL: %s of %s returned %d, not %d\n", function, name, rc, want);
		failures++;
	}
}

int main(int argc, char **argv)
{
	static const char *const names[] = { "system", "./system", "sysdir/../system" };
	char command[64];
	unsigned i;

	if (argc > 1)
		return argc - 1;

	mkdir("sysdir", 0777);
	for (i = 0; i < sizeof(names) / sizeof(*names); i++) {
		char *args[] = { (char *)names[i], "a", "b", NULL };
		FILE *f;

		sprintf(command, "%s a", names[i]);
		check("system()", names[i], system(command), 1);

		check("execv()", names[i], execv(names[i], args), 2);

		sprintf(command, "%s a b c", names[i]);
		f = popen(command, "r");
		check("popen()", names[i], f ? pclose(f) : -1, 3);
	}
	rmdir("sysdir");
	return failures;
}
