# libnix's tests:
#   make check                 host tests, with the host compiler
#   make check-target          target tests, under a simulator
#   make check-target SIM=volamos SIMFLAGS="--stack 4K --sanitize"
#   make build/<test>          one test
# Everything is built in $(O); V=1 shows the commands.

CC ?= cc
CFLAGS ?= -O -Wall

CROSS_CC ?= m68k-amigaos-gcc
CROSS_CXX ?= $(patsubst %gcc,%g++,$(CROSS_CC))
CROSS_CFLAGS ?= -O2 -fomit-frame-pointer -noixemul
SIM ?= vamos
SIMFLAGS ?= -s 4

O ?= build
Q = $(if $(V),,@)

all: check

# ---------------------------------------------------------------------------
# Target tests. Each one is <test>.c, linked ahead of the installed libraries
# with the library sources it names in <test>_SRCS, which are compiled as
# Makefile.m68k-amigaos compiles them, plus <test>_LIBFLAGS. <test>_CFLAGS
# and <test>_LIBS go to the test's own compile and link, and <test>_CRT, such
# as -mcrt=nix13, replaces the C runtime that CROSS_CFLAGS selects.

TARGET_TESTS = \
	access \
	aligned_alloc \
	amigalib \
	amigastubs \
	arc4random \
	atan2-zero \
	atan2f-zero \
	bsdsocket_missing \
	c99math \
	checkstack \
	clock \
	ctype \
	dup_close \
	fcmp \
	fcntl_ioctl \
	fcntl_ioctl_socket \
	fma \
	fnmatch \
	fread \
	frexpl \
	fstat \
	ftruncate \
	ftw \
	inet \
	intdiv \
	intdiv-nix13 \
	libnix4 \
	math_errno \
	mathfp \
	memset \
	mktemp \
	multibyte \
	popen \
	printf \
	printf_fmt \
	printf_ld \
	printf_s \
	qsort \
	rexxvars \
	rint \
	romtag \
	round \
	scanf_fmt \
	scanf_int \
	scanf_round \
	shared_init \
	sincos \
	sock_dup \
	spawn \
	sscanf \
	stack \
	strcmp \
	strto \
	strtod_end \
	sysinfo \
	system \
	vfprintf_test \
	vfwprintf_test \
	wctype \
	wmemset \
	wprintf

# Need a thread-enabled gcc, with its libstdc++ and libpthread: check-target
# runs them unless gcc's thread model is "single", and says SKIP if it is.
THREAD_TESTS = \
	cxa-dtors \
	setlocale_threads
THREAD_MODEL := $(shell $(CROSS_CC) -v 2>&1 | sed -n 's/^Thread model: //p')
RUN_TESTS = $(filter-out $(if $(findstring volamos,$(SIM)),,$(LIBRARY_TESTS) $(SHARED_TESTS) $(COMMAND_TESTS)),$(TARGET_TESTS)) \
	$(if $(filter-out single,$(THREAD_MODEL)),$(THREAD_TESTS))

# Need a TCP/IP stack, which volamos has with --net; they skip themselves
# without one.
NET_TESTS = fcntl_ioctl_socket sock_dup
NET_SIMFLAGS = $(if $(findstring volamos,$(SIM)),--net)

# Run on the installed libnix4.library, which volamos loads from the
# directory --libs-dir names; they run only under volamos.
LIBRARY_TESTS = libnix4

# Run on shared libraries built here in $(O)/<test>-libs, only under volamos.
SHARED_TESTS = shared_init

# Start commands through PIPE: and by AmigaDOS paths, only under volamos.
COMMAND_TESTS = popen spawn system

# Run without --sanitize, which reports writes below sp: __markstack() fills
# the free stack.
UNSANITIZED_TESTS = checkstack

# volamos runs the CPU and FPU the tests are built for, as
# baseboards/volamos.exp in m68k-amigaos-gcc does for check-c.
CROSS_CPU = $(word 1,$(subst -, ,$(patsubst -m%,%,$(filter -m68020% -m68030 -m68040 -m68060,$(CROSS_CFLAGS)))))
CPU_SIMFLAGS = $(if $(findstring volamos,$(SIM)),$(if $(CROSS_CPU),--cpu $(CROSS_CPU)) $(if $(filter -m68881 -mhard-float,$(CROSS_CFLAGS)),--fpu))

# The library's flags, FAST_MATH as in Makefile.m68k-amigaos.
FAST_MATH ?=
LIB_CFLAGS = -I../sources/headers -fno-builtin $(FAST_MATH) -D__libnix__ -fno-tree-loop-distribute-patterns

access_SRCS = ../sources/nix/extra/access.c

aligned_alloc_SRCS = $(addprefix ../sources/nix/stdlib/,aligned_alloc.c malloc.c realloc.c)

# amiga.lib's support functions; the library stubs come from the installed
# libamiga.a.
# -Wno-pointer-sign, as in Makefile.m68k-amigaos: the functions under test take
# STRPTR (unsigned char) strings, and the tests pass them string literals.
amigalib_SRCS = $(wildcard ../sources/amiga/misc/*.c)
amigalib_LIBFLAGS = -Os
amigalib_CFLAGS = -fno-builtin -Wno-pointer-sign

# The installed libamiga.a alone: stubs and LVO symbols, with the library
# bases of libstubs.a.
amigastubs_CFLAGS = -fno-builtin -Wno-pointer-sign

# Includes sources/amiga/misc/RexxVars.c, with OpenLibrary() answering for a
# mock rexxsyslib.library.
rexxvars_CFLAGS = -fno-builtin -Wno-pointer-sign

# The signed-zero assertions compare bits, so the tests themselves are built
# without fast-math and builtins.
atan2-zero_SRCS = ../sources/math/trans/atan2.c
atan2-zero_CFLAGS = -fno-fast-math -fno-builtin
atan2-zero_LIBS = -lm

atan2f-zero_SRCS = ../sources/math/trans/atan2f.c
atan2f-zero_CFLAGS = -fno-fast-math -fno-builtin
atan2f-zero_LIBS = -lm

checkstack_SRCS = ../sources/nix/misc/stkchk.c

c99math_SRCS = \
	$(addprefix ../sources/math/ldouble/, \
	  acoshl.c asinhl.c atanhl.c cbrtl.c copysignl.c erfcl.c erfl.c exp2l.c \
	  expm1l.c fdiml.c fmal.c fmaxl.c fminl.c ilogbl.c lgammal.c llrintl.c \
	  llroundl.c log1pl.c log2l.c logbl.c lrintl.c lroundl.c nanl.c \
	  nearbyintl.c nextafterl.c nexttowardl.c remainderl.c remquol.c rintl.c \
	  roundl.c scalblnl.c scalbnl.c tgammal.c truncl.c) \
	$(addprefix ../sources/math/mathfp/, \
	  exp2.c exp2f.c lgamma.c lgammaf.c log2f.c signgam.c tgamma.c tgammaf.c) \
	$(addprefix ../sources/math/common/, \
	  nexttoward.c nexttowardf.c)
c99math_LIBFLAGS = -I../sources/math/mathfp
c99math_CFLAGS = -fno-builtin
c99math_LIBS = -lm

clock_SRCS = \
	$(addprefix ../sources/nix/time/,time.c gettimeofday.c localtime.c clock_gettime.c) \
	$(addprefix ../sources/nix20/locale/,__gmtoffset.c setlocale.c)

fcmp_CFLAGS = -m68000

# F_DUPFD makes its copy with dup2(), and close() frees it; pipe() gives its
# ends their access modes.
FCNTL_DUP_SRCS = ../sources/nix/stdio/dup2.c ../sources/nix20/stdio/__initstdio.c ../sources/nix20/stdio/pipe.c

fcntl_ioctl_SRCS = $(addprefix ../sources/nix/extra/,fcntl.c __fcntl.c) ../sources/nix/stdio/ioctl.c \
	$(FCNTL_DUP_SRCS)

fcntl_ioctl_socket_SRCS = ../sources/nix/extra/__fcntl.c $(addprefix ../sources/socket/socket/,fcntl.c ioctl.c accept.c) \
	$(FCNTL_DUP_SRCS)
fcntl_ioctl_socket_LIBS = -lsocket

# Built with an FPU (-m68020 -m68881), it also checks the directed rounding modes.
fma_SRCS = ../sources/math/common/s_fma.c ../sources/math/common/sf_fma.c
fma_LIBFLAGS = -I../sources/math/mathfp
fma_CFLAGS = -fno-builtin
fma_LIBS = -lm

arc4random_SRCS = ../sources/nix/misc/getentropy.c \
	$(addprefix ../sources/nix/stdlib/,arc4random.c arc4random_uniform.c)

fnmatch_SRCS = ../sources/nix/extra/fnmatch.c
fnmatch_CFLAGS = -D_GNU_SOURCE

fread_SRCS = ../sources/nix/stdio/fread.c ../sources/nix/stdio/__srget.c

frexpl_SRCS = ../sources/math/extra/frexpl.c
frexpl_CFLAGS = -fno-fast-math -fno-builtin
frexpl_LIBS = -lm

dup_close_SRCS = $(addprefix ../sources/nix/stdio/,dup.c dup2.c) ../sources/nix20/stdio/__initstdio.c

bsdsocket_missing_SRCS = $(addprefix ../sources/socket/,arpa/inet_pton.c arpa/inet_ntop.c socket/addrinfo.c)
bsdsocket_missing_LIBS = -lsocket

sock_dup_SRCS = $(dup_close_SRCS)
sock_dup_LIBS = -lsocket

fstat_SRCS = ../sources/nix20/stdio/fstat.c

ftruncate_SRCS = ../sources/nix20/stdio/ftruncate.c

ftw_SRCS = ../sources/nix/extra/ftw.c ../sources/nix/extra/nftw.c
ftw_CFLAGS = -I../sources/headers

# The ctype macros warn when passed a plain char, which a run cannot reliably
# catch: an out-of-range lookup reads whatever precedes the table.
inet_SRCS = ../sources/socket/arpa/inet_aton.c ../sources/socket/arpa/inet_network.c
inet_LIBFLAGS = -Wall -Werror=char-subscripts

# The 68000's 32-bit multiply and divide helpers, against the installed
# libraries: nix20's call utility.library, nix13 takes libgcc's.
intdiv_CFLAGS = -m68000 -fno-builtin
intdiv-nix13_CFLAGS = $(intdiv_CFLAGS)
intdiv-nix13_CRT = -mcrt=nix13
libnix4_CRT = -mcrt=library

# Against the installed libraries, in both forms: test/math_errno.c, -m68000 and
# -m68020 -m68881.
math_errno_CFLAGS = -fno-builtin
math_errno_LIBS = -lm

mathfp_SRCS = $(addprefix ../sources/math/mathfp/,fmod.c fmodf.c frexp.c ldexp.c fabs.c fabsf.c)
mathfp_CFLAGS = -fno-builtin
mathfp_LIBS = -lm

memset_SRCS = ../sources/nix/string/memset.c
memset_CFLAGS = -fno-builtin

mktemp_SRCS = $(addprefix ../sources/nix/extra/,mktemp.c access.c)

# libm builds the printf family with float formatting.
printf_SRCS = ../sources/nix/stdio/__vfprintf_total_size.c ../sources/nix/stdio/vsprintf.c ../sources/math/stdio/ami_printf_math.c
printf_LIBFLAGS = -DFULL_SPECIFIERS
printf_LIBS = -lm

printf_ld_SRCS = $(printf_SRCS) ../sources/nix/stdio/vsnprintf.c
printf_ld_LIBFLAGS = -DFULL_SPECIFIERS
printf_ld_LIBS = -lm

printf_fmt_SRCS = $(printf_ld_SRCS) $(addprefix ../sources/nix/stdio/,__vfwprintf_total_size.c vswprintf.c)
printf_fmt_LIBFLAGS = -DFULL_SPECIFIERS
printf_fmt_LIBS = -lm

printf_s_SRCS = $(printf_ld_SRCS) $(addprefix ../sources/nix/stdio/,__vfwprintf_total_size.c vswprintf.c)
printf_s_LIBFLAGS = -DFULL_SPECIFIERS
printf_s_LIBS = -lm

rint_SRCS = $(addprefix ../sources/math/common/,s_llrint.c s_lrint.c sf_llrint.c sf_lrint.c)
rint_CFLAGS = -fno-builtin
rint_LIBS = -lm

# The startup code of -ramiga-lib, linked into a program.
romtag_SRCS = ../sources/startup/libinit.c
romtag_CFLAGS = -I../sources/headers

round_SRCS = ../sources/math/common/s_lround.c ../sources/math/common/s_llround.c
round_CFLAGS = -fno-builtin
round_LIBS = -lm

# -fno-builtin: the sin() and cos() of the same argument stay two calls.
sincos_SRCS = ../sources/math/double/sincos.c ../sources/math/float/sincosf.c ../sources/math/ldouble/sincosl.c
sincos_CFLAGS = -fno-builtin
sincos_LIBS = -lm

# bebbo's self-tests of the narrow and wide printf engines.
vfprintf_test_SRCS = ../sources/nix/stdio/__vfprintf_total_size.c ../sources/math/stdio/ami_printf_math.c
vfprintf_test_LIBFLAGS = -DFULL_SPECIFIERS
vfprintf_test_CFLAGS = -I../sources/headers -DFULL_SPECIFIERS
vfprintf_test_LIBS = -lm

vfwprintf_test_SRCS = $(addprefix ../sources/nix/stdio/,__vfwprintf_total_size.c vswprintf.c vfwprintf.c wprintf.c) ../sources/math/stdio/ami_printf_math.c
vfwprintf_test_LIBFLAGS = -DFULL_SPECIFIERS
vfwprintf_test_CFLAGS = -I../sources/headers -DFULL_SPECIFIERS
vfwprintf_test_LIBS = -lm

multibyte_SRCS = $(addprefix ../sources/nix/stdio/,mbtowc.c mblen.c mbstowcs.c wctomb.c wcstombs.c)

sscanf_SRCS = $(addprefix ../sources/nix/stdio/,sscanf.c vsscanf.c vfscanf.c __srget.c)

scanf_fmt_SRCS = $(sscanf_SRCS) $(addprefix ../sources/nix/stdio/,swscanf.c vswscanf.c vfwscanf.c fgetwc.c ungetwc.c)

scanf_int_SRCS = $(sscanf_SRCS) $(addprefix ../sources/nix/stdio/,swscanf.c vswscanf.c vfwscanf.c fgetwc.c ungetwc.c)

scanf_round_SRCS = $(sscanf_SRCS) $(addprefix ../sources/math/stdlib/,strtod.c strtof.c strtold.c __strtod_scan.c) \
	../sources/math/stdio/ami_scanf_math.c ../sources/math/stdio/ami_printf_math.c
scanf_round_LIBFLAGS = -DFULL_SPECIFIERS
scanf_round_LIBS = -lm

strtod_end_SRCS = $(scanf_round_SRCS) ../sources/math/stdlib/atof.c
strtod_end_LIBFLAGS = -DFULL_SPECIFIERS
strtod_end_LIBS = -lm

stack_SRCS = ../sources/misc/swapstack.c

strcmp_SRCS = ../sources/nix/string/strcmp.c
strcmp_CFLAGS = -fno-builtin

qsort_SRCS = ../sources/nix/stdlib/qsort.c

strto_SRCS = $(addprefix ../sources/nix/stdlib/,strtol.c strtoul.c strtoll.c strtoull.c wcstol.c)
strto_CFLAGS = -fno-builtin

sysinfo_SRCS = ../sources/nix20/misc/uname.c ../sources/nix/extra/getpid.c ../sources/nix20/stdlib/kill.c ../sources/nix/extra/sysconf.c

# Unix paths, which the toolchain builds libnix with.
system_SRCS = ../sources/nix20/extra/system.c ../sources/nix20/stdio/popen.c $(addprefix ../sources/nix/extra/,__amigacommand.c __amigapath.c __amigaquote.c)
system_LIBFLAGS = -DIXPATHS

wctype_SRCS = $(addprefix ../sources/nix/ctype/,towlower.c towupper.c)

wmemset_SRCS = ../sources/nix/string/wmemset.c

wprintf_SRCS = $(addprefix ../sources/nix/stdio/,__vfwprintf_total_size.c vswprintf.c vfwprintf.c wprintf.c) ../sources/math/stdio/ami_printf_math.c
wprintf_LIBFLAGS = -DFULL_SPECIFIERS
wprintf_LIBS = -lm

popen_SRCS = ../sources/nix20/stdio/popen.c

spawn_SRCS = ../sources/nix20/extra/posix_spawn.c ../sources/nix20/stdio/__initstdio.c \
	../sources/nix/extra/__amigaquote.c
spawn_LIBFLAGS = -DIXPATHS

setlocale_threads_LIBS = -lpthread -lm

cxa-dtors_LIBS = -lpthread -latomic

# shared_init opens libraries built from shared_init_lib.c with this tree's
# init_shared.c, compiled as Makefile.m68k-amigaos compiles it.
SHARED_INIT_LIBS = shared_init_ok shared_init_initexit shared_init_exitexit
shared_init_initexit_DEFS = -DINIT_EXIT
shared_init_exitexit_DEFS = -DEXIT_EXIT

$(O)/obj/shared_init/init_shared.o: ../sources/startup/init_shared.c
	@mkdir -p $(@D)
	$(Q)$(CROSS_CC) $(LIB_CFLAGS) -fbaserel -m68000 -Os -MMD -MP -c -o $@ $<

$(O)/shared_init-libs/%.library: shared_init_lib.c $(O)/obj/shared_init/init_shared.o
	@mkdir -p $(@D)
	$(Q)$(CROSS_CC) -shared -fbaserel -mcrt=nix20 -nostartfiles -Os $($*_DEFS) -o $@ \
	  $(O)/obj/shared_init/init_shared.o $< -Wl,-ulibVersionMajor=1,-ulibVersionMinor=0,-ulibName=$*

$(O)/shared_init: $(SHARED_INIT_LIBS:%=$(O)/shared_init-libs/%.library)

# A test's objects go in $(O)/obj/<test>/, so two tests may compile the same
# source with different flags.
test_objs = $(addprefix $(O)/obj/$(1)/,$(notdir $($(1)_SRCS:.c=.o)))
test_cflags = $(if $($(1)_CRT),$(filter-out -noixemul -mcrt=%,$(CROSS_CFLAGS)) $($(1)_CRT),$(CROSS_CFLAGS))

define lib_object
$(O)/obj/$(1)/$(notdir $(2:.c=.o)): $(2)
	@mkdir -p $$(@D)
	$$(Q)$$(CROSS_CC) $$(CROSS_CFLAGS) $$(LIB_CFLAGS) $$($(1)_LIBFLAGS) -MMD -MP -c -o $$@ $$<
endef

define test_program
$(foreach src,$($(1)_SRCS),$(eval $(call lib_object,$(1),$(src))))
$(O)/$(1): $(wildcard $(1).c) $(call test_objs,$(1))
	@mkdir -p $$(@D)
	$$(Q)$$(CROSS_CC) $$(call test_cflags,$(1)) -Wall $$($(1)_CFLAGS) -MMD -MP -MF $$@.d -MT $$@ -o $$@ \
	  $(wildcard $(1).c) $(call test_objs,$(1)) $$($(1)_LIBS)
endef

# The C++ tests use the installed libnix.
CXX_TESTS = ctype cxa-dtors

$(foreach t,$(filter-out $(CXX_TESTS),$(TARGET_TESTS) $(THREAD_TESTS)),$(eval $(call test_program,$(t))))

$(CXX_TESTS:%=$(O)/%): $(O)/%: %.cpp
	@mkdir -p $(@D)
	$(Q)$(CROSS_CXX) $(CROSS_CFLAGS) -fuse-cxa-atexit -std=gnu++23 -o $@ $< $($*_LIBS)

-include $(wildcard $(O)/*.d $(O)/obj/*/*.d)

# Each test runs in $(O), where it may create files, and prints its output
# only when it fails.
check-target: $(addprefix $(O)/,$(RUN_TESTS))
	$(Q)failed=0; \
	for t in $(filter-out $(RUN_TESTS),$(THREAD_TESTS)); do \
		echo "SKIP: $$t: gcc has no thread model"; \
	done; \
	for t in $(RUN_TESTS); do \
		flags="$(SIMFLAGS) $(CPU_SIMFLAGS)"; \
		case " $(UNSANITIZED_TESTS) " in *" $$t "*) flags="$(filter-out --sanitize,$(SIMFLAGS)) $(CPU_SIMFLAGS)";; esac; \
		case " $(NET_TESTS) " in *" $$t "*) flags="$$flags $(NET_SIMFLAGS)";; esac; \
		case " $(LIBRARY_TESTS) " in *" $$t "*) \
			lib=$$($(CROSS_CC) -mcrt=library -print-file-name=../libnix4.library); \
			flags="$$flags --libs-dir $$(dirname $$lib)";; \
		esac; \
		case " $(SHARED_TESTS) " in *" $$t "*) flags="$$flags --libs-dir $$t-libs";; esac; \
		if (cd $(O) && $(SIM) $$flags ./$$t) >$(O)/$$t.log 2>&1; then \
			if grep -q '^SKIP: ' $(O)/$$t.log; then sed -n "s/^SKIP: /SKIP: $$t: /p" $(O)/$$t.log; else echo "PASS: $$t"; fi; \
		else \
			echo "FAIL: $$t"; sed 's/^/    /' $(O)/$$t.log; failed=$$((failed + 1)); \
		fi; \
	done; \
	echo "$$failed of $(words $(RUN_TESTS)) target tests failed"; \
	test $$failed = 0

# ---------------------------------------------------------------------------
# Host tests. -iquote is searched for "quoted" includes only, so libnix's own
# stdio.h/string.h in sources/headers do not shadow the system ones.

$(O)/host/amigapath: amigapath.c ../sources/nix/extra/__amigapath.c ../sources/nix/extra/__amigacommand.c ../sources/headers/amigapath.h stabs.h
	@mkdir -p $(@D)
	$(Q)$(CC) $(CFLAGS) -iquote . -iquote ../sources/headers -o $@ amigapath.c

# atan2 and atan2f, normal and -ffast-math, with the Amiga IEEE calls stubbed.
HOST_MATH_CFLAGS = $(CFLAGS) -std=c99 -fno-builtin -fno-fast-math
HOST_ATAN_TESTS = $(addprefix $(O)/host/,atan2-zero atan2-zero-fast atan2f-zero atan2f-zero-fast)
HOST_ATAN_HEADERS = host/proto/mathieeesingtrans.h host/proto/mathieeedoubtrans.h

$(O)/host/atan-stub.o: host/atan-stub.c $(HOST_ATAN_HEADERS)
	@mkdir -p $(@D)
	$(Q)$(CC) $(HOST_MATH_CFLAGS) -c -o $@ $<

$(O)/host/%-test.o: %-zero.c
	@mkdir -p $(@D)
	$(Q)$(CC) $(HOST_MATH_CFLAGS) -DLIBNIX_HOST_TEST -c -o $@ $<

$(O)/host/%-normal.o: ../sources/math/trans/%.c $(HOST_ATAN_HEADERS)
	@mkdir -p $(@D)
	$(Q)$(CC) $(HOST_MATH_CFLAGS) -D$*=libnix_$* -Ihost -c -o $@ $<

$(O)/host/%-fast.o: ../sources/math/trans/%.c $(HOST_ATAN_HEADERS)
	@mkdir -p $(@D)
	$(Q)$(CC) $(HOST_MATH_CFLAGS) -ffast-math -D$*=libnix_$* -Ihost -c -o $@ $<

$(O)/host/%-zero: $(O)/host/%-test.o $(O)/host/%-normal.o $(O)/host/atan-stub.o
	$(Q)$(CC) $(HOST_MATH_CFLAGS) $(LDFLAGS) -o $@ $^ -lm $(LDLIBS)

$(O)/host/%-zero-fast: $(O)/host/%-test.o $(O)/host/%-fast.o $(O)/host/atan-stub.o
	$(Q)$(CC) $(HOST_MATH_CFLAGS) $(LDFLAGS) -o $@ $^ -lm $(LDLIBS)

check-atan2: $(HOST_ATAN_TESTS)
	$(Q)for t in $^; do ./$$t || exit 1; done

check: $(O)/host/amigapath check-atan2
	$(Q)./$(O)/host/amigapath

clean:
	rm -rf $(O)

.PHONY: all check check-atan2 check-target clean
.SECONDARY:
