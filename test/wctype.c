/* towlower and towupper agree with tolower and toupper on the 256
   characters of the ctype table, and return every other wide character
   unchanged, without reading past the table: WEOF, and characters above
   0xff. */
#include <ctype.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>

static int fail;

static void check(const char *f, wint_t c, wint_t got, wint_t want)
{
	if (got != want) {
		printf("%s(%#lx) = %#lx, want %#lx\n", f, (unsigned long)c, (unsigned long)got,
		       (unsigned long)want);
		fail = 1;
	}
}

int main(void)
{
	static const wint_t same[] = { WEOF, 0x100, 0x141, 0x1e9e, 0xffff, 0x10000, 0x7fffffff };
	unsigned i;
	int c;

	for (c = 0; c < 0x100; c++) {
		check("towlower", c, towlower(c), tolower(c));
		check("towupper", c, towupper(c), toupper(c));
	}
	check("towlower", L'A', towlower(L'A'), L'a');
	check("towupper", L'z', towupper(L'z'), L'Z');
	for (i = 0; i < sizeof same / sizeof same[0]; i++) {
		check("towlower", same[i], towlower(same[i]), same[i]);
		check("towupper", same[i], towupper(same[i]), same[i]);
	}

	if (!fail) {
		printf("wctype: ok\n");
	}
	return fail;
}
