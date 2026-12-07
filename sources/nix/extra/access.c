#include <dos/dos.h>
#include <proto/dos.h>
#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>

int access(const char *name, int mode) {
	struct stat st;

	if (stat(name, &st) != 0)
		/* a file opened with MODE_NEWFILE holds an exclusive lock: it
		   exists even though it cannot be locked now.  mktemp() relies
		   on this to skip the name of a temporary file still open. */
		return mode == F_OK && IoErr() == ERROR_OBJECT_IN_USE ? 0 : -1;

	/* X_OK on a directory is the permission to search it, which AmigaDOS
	   always gives */
	if (S_ISDIR(st.st_mode))
		st.st_mode |= S_IXUSR;
	/* R_OK, W_OK and X_OK are the owner's bits of st_mode, shifted */
	if (mode & ~(st.st_mode >> 6)) {
		errno = EACCES;
		return -1;
	}
	return 0;
}
