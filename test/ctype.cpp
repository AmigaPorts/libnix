// The classic locale of libstdc++, which uses libnix's _ctype_ table, must
// agree with <ctype.h> in the "C" locale, which a program starts in.

#include <cctype>
#include <clocale>
#include <cstdio>
#include <cstring>
#include <locale>
#include <sstream>
#include <string>

static int failures;

static const auto &facet = std::use_facet<std::ctype<char>>(std::locale::classic());

static void check(const char *name, std::ctype_base::mask mask, int (*function)(int))
{
    for (int c = 0; c < 256; c++) {
        if (facet.is(mask, static_cast<char>(c)) != (function(c) != 0)) {
            std::printf("FAIL: %s(0x%02x)\n", name, c);
            failures++;
        }
    }
}

int main()
{
    // A program starts in the "C" locale, as in glibc.
    const char *name = std::setlocale(LC_ALL, nullptr);
    if (!name || std::strcmp(name, "C") != 0) {
        std::printf("FAIL: starts in \"%s\"\n", name ? name : "(null)");
        failures++;
    }
    for (int c = 128; c < 256; c++) {
        if (facet.is(std::ctype_base::mask(~0), static_cast<char>(c))) {
            std::printf("FAIL: 0x%02x is in a class of the \"C\" locale\n", c);
            failures++;
        }
    }

    check("isalnum", std::ctype_base::alnum, std::isalnum);
    check("isalpha", std::ctype_base::alpha, std::isalpha);
    check("iscntrl", std::ctype_base::cntrl, std::iscntrl);
    check("isdigit", std::ctype_base::digit, std::isdigit);
    check("isgraph", std::ctype_base::graph, std::isgraph);
    check("islower", std::ctype_base::lower, std::islower);
    check("isprint", std::ctype_base::print, std::isprint);
    check("ispunct", std::ctype_base::punct, std::ispunct);
    check("isspace", std::ctype_base::space, std::isspace);
    check("isupper", std::ctype_base::upper, std::isupper);
    check("isxdigit", std::ctype_base::xdigit, std::isxdigit);

    // AmigaPorts/m68k-amigaos-gcc#492
    std::istringstream input{"one two"};
    std::string one, two;
    input >> one >> two;
    if (one != "one" || two != "two") {
        std::printf("FAIL: '%s' '%s'\n", one.c_str(), two.c_str());
        failures++;
    }
    return failures != 0;
}
