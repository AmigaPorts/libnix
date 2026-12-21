#include <string.h>

#include <exec/execbase.h>
#include <proto/dos.h>
#include <proto/exec.h>

#define __libnix__ 1
#include "stabs.h"

#pragma GCC push_options
#pragma GCC optimize ("-O2")

register unsigned long * __sp asm("sp");

extern UWORD *__SaveSP;

/*
 * Get the bounds of the stack the program runs on, or return 0 if sp is
 * outside them. A Kickstart 1.3 Shell runs a command on a stack of its own,
 * which the task structure does not describe: its top is 12 bytes above the
 * entry sp saved by the startup code, and its size is at 4(sp).
 */
static int stack_bounds(unsigned long **lower, unsigned long **upper) {
	struct ExecBase *SysBase = *(struct ExecBase **) 4;
	struct Task * task = SysBase->ThisTask;
	char *lo = task->tc_SPLower;
	char *hi = task->tc_SPUpper;

	if ((char *)__sp < lo || (char *)__sp >= hi) {
		hi = (char *)__SaveSP + 12;
		lo = hi - ((ULONG *)__SaveSP)[1];
		if ((char *)__sp < lo || (char *)__sp >= hi) {
			return 0;
		}
	}
	*lower = (unsigned long *)lo;
	*upper = (unsigned long *)hi;
	return 1;
}

void __markstack() {
	unsigned long *p, *upper;

	if (!stack_bounds(&p, &upper)) {
		return;
	}
	while (p < __sp) {
		*p = 0xDEADBEEFUL ^ (unsigned long)p;
		++p;
	}
}

__entrypoint
static void pc(char c asm("d0"), char * to asm("a3")) {
	asm volatile("move.b d0,(a3)+");
}

void __checkstack() {
	struct ExecBase *SysBase = *(struct ExecBase **) 4;
	struct Process * process = (struct Process *) SysBase->ThisTask;
	unsigned long *p, *upper;

	if (!stack_bounds(&p, &upper)) {
		return;
	}
	while (p < __sp) {
		if (*p != (0xDEADBEEFUL ^ (unsigned long)p)) {
			break;
		}
		++p;
	}
	--p;

	struct DOSBase * DOSBase = (struct DOSBase *)OldOpenLibrary((UBYTE*)"dos.library");
	UBYTE buf[32];
	long sz = ((char *)upper - (char *)p);
	RawDoFmt((CONST_STRPTR)"used stack %ld\r\n", &sz, (VOID (*)())pc, buf);
	Write(process->pr_COS, buf, strlen(buf));
	CloseLibrary((struct Library *)DOSBase);
}

ADD2INIT(__markstack, -69);
ADD2EXIT(__checkstack, -69);
