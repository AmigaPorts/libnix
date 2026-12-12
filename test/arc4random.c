/* getentropy fills up to 256 bytes and no more, with bytes that differ from
   call to call; above 256 it fails with EIO, as with glibc. arc4random,
   seeded from it, gives values that differ, and arc4random_uniform stays
   below its bound. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int fail;

static void check(int ok, const char *what)
{
	if (!ok) {
		printf("%s\n", what);
		fail = 1;
	}
}

int main(void)
{
	unsigned char a[260], b[260];
	int i, all_same = 1;

	memset(a, 0x5a, sizeof a);
	check(getentropy(a, 256) == 0, "getentropy(256) failed");
	for (i = 256; i < 260; i++) {
		check(a[i] == 0x5a, "getentropy(256) wrote past the end");
	}

	/* an odd length at an odd address */
	memset(b, 0x5a, sizeof b);
	check(getentropy(b + 1, 7) == 0, "getentropy(7) failed");
	check(b[0] == 0x5a && b[8] == 0x5a, "getentropy(7) wrote outside the buffer");

	check(getentropy(b, 0) == 0, "getentropy(0) failed");

	errno = 0;
	check(getentropy(b, 257) == -1 && errno == EIO, "getentropy(257) did not fail with EIO");

	check(getentropy(b, 256) == 0, "second getentropy(256) failed");
	check(memcmp(a, b, 256) != 0, "two calls gave the same bytes");
	for (i = 1; i < 256; i++) {
		if (a[i] != a[0]) {
			all_same = 0;
		}
	}
	check(!all_same, "getentropy gave 256 equal bytes");

	check(arc4random() != arc4random() || arc4random() != arc4random(), "arc4random() repeats");
	memset(a, 0, sizeof a);
	arc4random_buf(a + 1, 100);
	check(a[0] == 0 && a[101] == 0, "arc4random_buf wrote outside the buffer");
	for (i = 0; i < 100; i++) {
		check(arc4random_uniform(10) < 10, "arc4random_uniform(10) out of range");
	}
	check(arc4random_uniform(1) == 0, "arc4random_uniform(1) is not 0");

	if (!fail) {
		printf("arc4random: ok\n");
	}
	return fail;
}
