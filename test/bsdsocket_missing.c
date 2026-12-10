/* Without a TCP/IP stack, or with one that has only the AmiTCP API, the
   Roadshow functions fail with ENOSYS rather than call a missing vector. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

static int enosys(const char *call, int failed)
{
	if (failed && errno == ENOSYS) {
		return 0;
	}
	printf("%s: failed %d, errno %d; want ENOSYS\n", call, failed, errno);
	return 1;
}

int main(void)
{
	unsigned char addr[16] = { 0 };
	char text[INET6_ADDRSTRLEN];
	struct addrinfo *res = NULL;
	struct sockaddr_in sa;
	int fail = 0;

	errno = 0;
	fail |= enosys("inet_pton", inet_pton(AF_INET, "1.2.3.4", addr) == -1);
	errno = 0;
	fail |= enosys("inet_ntop", inet_ntop(AF_INET, addr, text, sizeof text) == NULL);
	errno = 0;
	fail |= enosys("getaddrinfo", getaddrinfo("localhost", "80", NULL, &res) == EAI_SYSTEM);
	freeaddrinfo(res);
	memset(&sa, 0, sizeof sa);
	sa.sin_family = AF_INET;
	errno = 0;
	fail |= enosys("getnameinfo", getnameinfo((struct sockaddr *)&sa, sizeof sa, text,
						  sizeof text, NULL, 0, 0) == EAI_SYSTEM);
	if (strcmp(gai_strerror(EAI_SYSTEM), "System error") != 0) {
		printf("gai_strerror(EAI_SYSTEM) = \"%s\"\n", gai_strerror(EAI_SYSTEM));
		fail = 1;
	}
	return fail;
}
