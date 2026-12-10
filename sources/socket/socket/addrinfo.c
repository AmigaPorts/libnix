#include "socket.h"

#include <errno.h>

/* Roadshow's address functions.  Without them, getaddrinfo() and
   getnameinfo() fail with EAI_SYSTEM and errno ENOSYS.  */

void freeaddrinfo(struct addrinfo *ai) {
	if (BSDSOCKET_HAS(LVO_FREEADDRINFO)) {
		__freeaddrinfo_base(SocketBase, ai);
	}
}

int getaddrinfo(const char *restrict nodename,
       const char *restrict servname,
       const struct addrinfo *restrict hints,
       struct addrinfo **restrict res) {
	if (!BSDSOCKET_HAS(LVO_GETADDRINFO)) {
		errno = ENOSYS;
		return EAI_SYSTEM;
	}
	return __getaddrinfo_base(SocketBase, nodename, servname, hints, res);
}

int getnameinfo(const struct sockaddr *addr, socklen_t addrlen,
                char *host, socklen_t hostlen,
                char *serv, socklen_t servlen, int flags) {
	if (!BSDSOCKET_HAS(LVO_GETNAMEINFO)) {
		errno = ENOSYS;
		return EAI_SYSTEM;
	}
	return __getnameinfo_base(SocketBase, addr, addrlen, host, hostlen, serv, servlen, flags);
}

const char * gai_strerror(int ecode) {
	if (!BSDSOCKET_HAS(LVO_GAI_STRERROR)) {
		return ecode == EAI_SYSTEM ? "System error" : "Unknown error";
	}
	return (const char *)__gai_strerror_base(SocketBase, ecode);
}
