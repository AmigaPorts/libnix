#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

/* There is no posix_spawn(), and so no child to wait for.  */

pid_t wait(int *wstatus) {
	errno = ECHILD;
	return -1;
}

pid_t waitpid(pid_t pid, int *wstatus, int options) {
	return wait(wstatus);
}
