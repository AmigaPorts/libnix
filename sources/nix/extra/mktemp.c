#include <proto/exec.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

char *mktemp(char *buf) {
	long pid = (long) FindTask(0L);
	char *c = buf;

	while (*c++) {
	}
	--c;

	while (c > buf && c[-1] == 'X') {
		*--c = pid % 10 + '0';
		pid /= 10;
	}

	if (*c) {
		for (*c = 'A'; *c <= 'Z'; (*c)++) {
			if (access(buf, 0)) {
				return buf;
			}
		}
		*buf = 0;
	}

	return buf;
}

/* mkdtemp() creates the directory: the caller only gets its name if it
   exists. */
char *mkdtemp(char *buf) {
	if (mkdir(mktemp(buf), 0700) != 0)
		return NULL;
	return buf;
}

/* mkstemp() opens the file for reading and writing: without O_RDWR the
   access mode is O_RDONLY (0), and fcntl(F_GETFL) reports that. */
int mkstemp(char *template) {
	char *buf = mktemp(template);
	return open(buf, O_RDWR | O_CREAT | O_TRUNC | O_EXCL, 0600);
}
