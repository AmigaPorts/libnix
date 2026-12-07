#include <errno.h>
#include <sched.h>
#include <spawn.h>
#include <stdlib.h>

/* The attributes of posix_spawn(), which AmigaOS has no use for: it has no
   process groups, signal masks or scheduling policies.  */

struct __posix_spawnattr {
	short flags;
	pid_t pgroup;
	struct sched_param schedparam;
	int schedpolicy;
	sigset_t sigdefault;
	sigset_t sigmask;
};

int posix_spawnattr_init(posix_spawnattr_t *attr) {
	*attr = calloc(1, sizeof(**attr));
	return *attr ? 0 : ENOMEM;
}

int posix_spawnattr_destroy(posix_spawnattr_t *attr) {
	free(*attr);
	return 0;
}

#define GET(type, name) \
int posix_spawnattr_get##name(const posix_spawnattr_t *attr, type *value) { \
	*value = (*attr)->name; \
	return 0; \
}

#define SET(type, name) \
int posix_spawnattr_set##name(posix_spawnattr_t *attr, type value) { \
	(*attr)->name = value; \
	return 0; \
}

#define SETP(type, name) \
int posix_spawnattr_set##name(posix_spawnattr_t *attr, const type *value) { \
	(*attr)->name = *value; \
	return 0; \
}

GET(short, flags)
SET(short, flags)
GET(pid_t, pgroup)
SET(pid_t, pgroup)
GET(int, schedpolicy)
SET(int, schedpolicy)
GET(struct sched_param, schedparam)
SETP(struct sched_param, schedparam)
GET(sigset_t, sigdefault)
SETP(sigset_t, sigdefault)
GET(sigset_t, sigmask)
SETP(sigset_t, sigmask)
