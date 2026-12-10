#include "socket.h"

#include <errno.h>

int inet_pton(int af, const char *restrict src, void *restrict dst) {
	if (!BSDSOCKET_HAS(LVO_INET_PTON)) {
		errno = ENOSYS;
		return -1;
	}
	return __inet_pton_base(SocketBase, af, (STRPTR)src, dst);
}
