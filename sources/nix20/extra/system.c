#include <stdlib.h>
#include <dos/dos.h>
#include <utility/tagitem.h>
#include <proto/dos.h>
#include <errno.h>
#include <string.h>
#include "amigapath.h"

int system(const char *string) {
	char *line;
	int rc;

	if (string == NULL) {
		errno = EINVAL;
		return -1;
	}
	if ((line = __amigacommand(string)) == NULL) {
		errno = ENOMEM;
		return -1;
	}
#ifndef __KICK13__
	if (((struct Library*) DOSBase)->lib_Version >= 36) {
		static struct TagItem notags[] = { { TAG_END, 0 } };
		rc = SystemTagList((CONST_STRPTR )line, notags);
	} else
#endif
		rc = (int) ~Execute((STRPTR )line, Input(), Output());
	if (line != string)
		free(line);
	return rc;
}
#if 0
int execvp(const char *file, char *const argv[]) {
	return execv(file, argv);
}
#endif
asm(".globl _execvp; _execvp = _execv");

/* Writes s at p in double quotes, as the shell and ReadArgs() read it, and
   returns the end.  */
static char *quote(char *p, const char *s) {
	*p++ = '"';
	for (; *s; s++) {
		if (*s == '"' || *s == '*')
			*p++ = '*';
		*p++ = *s;
	}
	*p++ = '"';
	return p;
}

int execv(const char *path, char *const argv[]) {
	char *const *arg;
	char *cmd, *p;
	size_t len = 2 * strlen(path) + 3;
	int rc;

	for (arg = argv; *arg; arg++)
		len += 2 * strlen(*arg) + 3;
	if ((cmd = malloc(len)) == NULL) {
		errno = ENOMEM;
		return -1;
	}

	p = strpbrk(path, " \t\"*") ? quote(cmd, path) : stpcpy(cmd, path);
	for (arg = *argv ? argv + 1 : argv; *arg; arg++) {
		*p++ = ' ';
		p = quote(p, *arg);
	}
	*p = '\0';

	rc = system(cmd);
	free(cmd);
	return rc;
}

int execve(const char *path, char *const argv[], char *const envp[]) {
	return execv(path, argv);
}

pid_t fork(void) {
	return 0;
}
