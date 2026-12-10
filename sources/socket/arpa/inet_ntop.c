#include "socket.h"

#include <errno.h>

const char *inet_ntop(int af, const void *restrict src, char *restrict dst, socklen_t size) {
	if (!BSDSOCKET_HAS(LVO_INET_NTOP)) {
		errno = ENOSYS;
		return NULL;
	}
	return (const char *)__inet_ntop_base(SocketBase, af, (APTR)src, (STRPTR)dst, size);
}
