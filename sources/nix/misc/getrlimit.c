/* getrlimit and setrlimit, the same as newlib's.  AmigaOS enforces no limit
   but the size of a task's stack, so setrlimit() only stores the values, and
   getrlimit() reports no more stack than the task has.  */
#include <errno.h>
#include <sys/resource.h>
#include <proto/exec.h>

static struct rlimit limits[RLIM_NLIMITS] = {
	[0 ... RLIM_NLIMITS - 1] = { RLIM_INFINITY, RLIM_INFINITY }
};

__stdargs int getrlimit(int resource, struct rlimit *rlim) {
	if ((unsigned)resource >= RLIM_NLIMITS) {
		errno = EINVAL;
		return -1;
	}
	*rlim = limits[resource];
	if (resource == RLIMIT_STACK) {
		struct Task *task = FindTask(NULL);
		rlim_t size = (char *)task->tc_SPUpper - (char *)task->tc_SPLower;
		if (rlim->rlim_cur > size)
			rlim->rlim_cur = size;
		if (rlim->rlim_max > size)
			rlim->rlim_max = size;
	}
	return 0;
}

__stdargs int setrlimit(int resource, const struct rlimit *rlim) {
	if ((unsigned)resource >= RLIM_NLIMITS || rlim->rlim_cur > rlim->rlim_max) {
		errno = EINVAL;
		return -1;
	}
	limits[resource] = *rlim;
	return 0;
}
