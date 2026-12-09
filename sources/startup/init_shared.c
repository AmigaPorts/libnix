#include <amistdio.h>
#include <string.h>
#include <exec/execbase.h>
#include <exec/resident.h>
#include <proto/dos.h>
#include <proto/exec.h>

extern void exit(int);

#pragma GCC push_options
#pragma GCC optimize ("-Os")
#pragma GCC optimize ("-fno-toplevel-reorder")
#pragma GCC optimize ("-fomit-frame-pointer")

// make cli happy
long __safefail(void) {
	return -1;
}

// library header stuff - kind of forward decls - results in a rom tag directly behind the cli-do-nothing-function.
// the real values are defined at the end.
const struct Resident __RomTag;
const char __libName[80];

// place into data segment -> init with zero
// One object, as gcc may reorder separate ones: the library base must start
// the data segment, since __LibOpen copies the data from &__lib and points a4
// at the copy as ___a4_init points at __lib, and the list must follow it,
// since in each copy its place becomes the node __LibOpen links into it.
__attribute__((section(".data")))
struct {
	struct Library lib;
	// track all instantiated libs, the lib_Sum fields is used to track the opening Task
	struct List list;
} __libdata = {
	.lib = {
		.lib_Node = {
			.ln_Type = NT_LIBRARY,
			.ln_Name = (char *)__libName,
		},
		.lib_Flags = LIBF_CHANGED | LIBF_SUMUSED,
	},
};
#define __lib __libdata.lib
#define __libList __libdata.list
// ld writes the version and revision into the library base by this name.
asm(".globl ___lib\n.set ___lib,___libdata");

const char __libName[80] = { 0 };
const APTR __FuncTable__[];

struct ExecBase *SysBase = 0;
struct Library *__theParentLib = 0;
long __segList = 0;

// needed per instance
unsigned short __cleanupflag = 0;
long __save_a4;
long __save_sp;

// exit() in an init or exit function returns through this to
// __callfuncs_catch(), with __exit_set.
void *__exit_buf[5];
long __exit_set;

struct A4List {
	struct A4List * next;
	void * code;
	ULONG a4;
} __a4List;

__attribute__((section(".list___INIT_LIST__")))
const int __INIT_LIST__[1] = { 0 };
__attribute__((section(".list___EXIT_LIST__")))
const int __EXIT_LIST__[1] = { 0 };

__attribute__((section(".dlist___LIB_LIST__")))
int __LIB_LIST__[1] = { 0 };

__attribute__((section(".list___CTOR_LIST__")))
const int __CTOR_LIST__[1] = { 0 };

__attribute__((section(".list___DTOR_LIST__")))
const int __DTOR_LIST__[1] = { 0 };

// the section for the exported functions
__attribute__((section(".dlist_so_export")))
long __so_xlib_export[1] = { 0 };

__attribute__((section(".end_of_lists")))
const int __ZZZ_LIST__[1] = { 0 };
__attribute__((section(".end_of_dlists")))
int __ZZZ_DLIST__[1] = { 0 };

/* How far a4 points past the start of the data, as ___a4_init does
   (binutils' ld/scripttempl/amiga_bss.sc): -fbaserel code reaches the data
   with signed 16-bit displacements from a4, which then cover its first 64 KB.
   Each instance's data starts with its library base.  */
#define A4_BIAS 0x7ffe
#define STR_(x) #x
#define STR(x) STR_(x)

/* The library's vectors: the trampolines at the end of this file, which
   save the caller's a4, load the library's and call the C functions below,
   which run with it as any -fbaserel code does.  __LibInit, __LibOpen and
   __LibExpunge run with the parent's data, ___a4_init; __LibClose and
   __ResolveSymbols with the data of the instance that exec passes in a6.  */
APTR __LibInit(long segList asm("a0"), struct Library *parentLib asm("d0"), struct ExecBase *sysBase asm("a6"));
struct Library *__LibOpen(struct Library *parentLib asm("a6"));
long __LibClose(struct Library *childLib asm("a6"));
long __LibExpunge(struct Library *parentLib asm("a6"));
char const *__ResolveSymbols(long *p asm("a0"), struct Library *childLib asm("a6"));

void __callfuncs(const int *p asm("a2"), unsigned short prioo asm("d2"));

// Run the functions of an init or exit list.  1 if one of them called
// exit().  An init list ends there; an exit list goes on with the next
// priority, so that the teardown below it still runs.
static long __callfuncs_catch(const int *p, unsigned short order) {
	if (__builtin_setjmp(__exit_buf)) {
		__exit_set = 0;
		if (order != 0 && __cleanupflag != 0xffff) {
			// __callfuncs runs the priority in __cleanupflag, then the
			// next one above it
			++__cleanupflag;
			__callfuncs_catch(p, order);
		}
		return 1;
	}
	__exit_set = 1;
	__callfuncs(p, order);
	__exit_set = 0;
	return 0;
}

static inline VOID __NewList(struct List *_NewList_list) {
	_NewList_list->lh_TailPred = (struct Node*) _NewList_list;
	_NewList_list->lh_Head = (struct Node*) &_NewList_list->lh_Tail;
	_NewList_list->lh_Tail = 0;
}

// init the library. defer real init stuff to LibOpen!
APTR __LibInit_c(long __segListIn asm("a0"), struct Library *parentLib asm("d0"), struct ExecBase *__sysBase asm("a6")) {
#if 0
	{
	struct DosLibrary * DOSBase = (struct DosLibrary *)OldOpenLibrary("dos.library");
	Printf("neg=%ld, pos=%ld\n", parentLib->lib_NegSize, parentLib->lib_PosSize);
	Flush(Output());
	CloseLibrary(&DOSBase->dl_lib);
	}
#endif

	/* setup private data */
	SysBase = __sysBase;
	__theParentLib = parentLib;
	__segList = __segListIn;

	// ld writes the id string, and points rt_IdString at it: read the
	// resident tag as ld left it, not as initialized here.
	const struct Resident *romTag = &__RomTag;
	asm("" : "+a"(romTag));

	/* set up header data */
	parentLib->lib_Node.ln_Type = NT_LIBRARY;
	parentLib->lib_Node.ln_Name = romTag->rt_Name;
	parentLib->lib_Flags = LIBF_CHANGED | LIBF_SUMUSED;
	parentLib->lib_Version = __lib.lib_Version;
	parentLib->lib_Revision = __lib.lib_Revision;
	parentLib->lib_IdString = romTag->rt_IdString;

	CopyMem(parentLib, &__lib, sizeof(__lib));

	__NewList(&__libList);

	/* this will be added to SysBase->LibList */
	return parentLib;
}

// bye bye library
long __LibExpunge_c(struct Library *parentLib asm("a6")) {
	/* set delayed expunge flag */
	parentLib->lib_Flags |= LIBF_DELEXP;

	long sl = __segList;
	/* still in use? */
	if (!parentLib->lib_OpenCnt) {
		/* remove lib from SysBase->LibList */
		Remove(&parentLib->lib_Node);

		// free the allocated ram of the lib's struct
		int neg = parentLib->lib_NegSize;
		FreeMem((-neg + (char* )parentLib), neg + parentLib->lib_PosSize);
	}
	/* return the seglist for UnLoadSeg() */
	return sl;
}

// open the library: the instance of the calling task, if it has one
struct Library *__LibOpen_find_c(struct Library *parentLib asm("a6")) {
	// Forbid is on - increase the counter
	++parentLib->lib_OpenCnt;

	/* clear delayed expunge flag */
	parentLib->lib_Flags &= ~LIBF_DELEXP;

	struct Task *task = SysBase->ThisTask;
	// search the List if the task already opened this library.
	for (struct Node *node = __libList.lh_Head; node != (struct Node*) &__libList.lh_Tail; node = node->ln_Succ) {
		struct Library *childLib = (struct Library*) node->ln_Name;
		if (childLib->lib_Sum == (ULONG) task) {
			++childLib->lib_OpenCnt;
			return childLib;
		}
	}
	return 0;
}

// open the library: a new instance, still to be initialized by __LibOpen_init_c
struct Library *__LibOpen_new_c(struct Library *parentLib asm("a6")) {
	// get memory per lib
	unsigned sz = parentLib->lib_PosSize + parentLib->lib_NegSize;
	char *to = (char*) AllocVec(sz, MEMF_PUBLIC);
	if (!to) {
		--parentLib->lib_OpenCnt;
		return 0;
	}

	// copy jump table
	CopyMemQuick(((char* )parentLib) - parentLib->lib_NegSize, to, parentLib->lib_NegSize);

	to += parentLib->lib_NegSize;

	// copy data segment
	CopyMemQuick(&__lib, to, parentLib->lib_PosSize);

	struct Library *childLib = (struct Library*) to;
	childLib->lib_Sum = (ULONG) SysBase->ThisTask;
	childLib->lib_OpenCnt = 1;
	struct Node* node = (struct Node* )&childLib[1];
	node->ln_Name = (char *)childLib;
	AddHead(&__libList, node); // the child's libList as node...

	// apply datadata relocs, from the linker's table, which is not a4-relative
	long *p;
	asm volatile("lea	___datadata_relocs,%0" : "=a"(p));
	long count = *p++;
	long diff = (char*) &__lib - to;
	while (count > 0) {
		long t = (long) *p++;
		*(long*)(t + to) -= diff;
		--count;
	}
	CacheClearU();
	return childLib;
}

// open the library: initialize a new instance, with its data
struct Library *__LibOpen_init_c(struct Library *childLib asm("a0")) {
	// run init; an instance whose init called exit() is freed, and queues
	// nothing
	if (__callfuncs_catch(&__INIT_LIST__[1], 0)) {
		__LibClose(childLib);
		return 0;
	}

	// queue the library into pr_Task->tc_TrapData
	struct Task *task = SysBase->ThisTask;
	__a4List.next = (struct A4List *)task->tc_TrapData;
	__a4List.code = __LibOpen;
	__a4List.a4 = (ULONG)&__lib + A4_BIAS;
	task->tc_TrapData = &__a4List;

	return childLib;
}

// The a4 of the calling task's instance, for __restore_a4, or 0.  It runs
// with the caller's a4, so it reads no data.
ULONG __find_a4(void) {
	struct ExecBase * SysBase = *(struct ExecBase **)4;
	struct Task * task = SysBase->ThisTask;
	struct A4List * a4i = (struct A4List *)task->tc_TrapData;
	while (a4i) {
		if (a4i->code == __LibOpen)
			return a4i->a4;
		a4i = a4i->next;
	}
	return 0;
}

// close the library: with the instance's data.  Return 1 if it freed the
// instance, still in Forbid(), for __LibClose_last_c.
long __LibClose_c(struct Library *childLib asm("a6")) {
	Forbid();
	--__theParentLib->lib_OpenCnt;
	// still in user
	if (--childLib->lib_OpenCnt) {
		Permit();
		return 0;
	}
	// disable forbid during cleanup
	Permit();

	// run exit
	__cleanupflag ^= -1;
	__callfuncs_catch(&__EXIT_LIST__[1], -1);

	// forbid again
	Forbid();
	// unlink the instance from its opener's tc_TrapData, then free it.  One
	// whose init failed was never linked, and the resident startups keep a
	// raw a4 in tc_TrapData, which is no list to walk.
	struct Task *task = (struct Task *)childLib->lib_Sum;
	if (__a4List.code)
		for (struct A4List **pp = (struct A4List **)&task->tc_TrapData; *pp; pp = &(*pp)->next)
			if (*pp == &__a4List) {
				*pp = __a4List.next;
				break;
			}
	Remove((struct Node* )&childLib[1]);
	FreeVec(((char* )childLib) - childLib->lib_NegSize);
	return 1;
}

// close the library: with the parent's data, after the last close of an instance
long __LibClose_last_c(void) {
	long r = 0;
	/* one less user */
	if (!__theParentLib->lib_OpenCnt && (__theParentLib->lib_Flags & LIBF_DELEXP))
		r = __LibExpunge_c(__theParentLib);
	Permit();
	return r;
}


extern char __export_stubs_start;
extern char __export_stubs_end;

static char const * __so_xlib_init(char const *name, void **to, ULONG a4) {
	long *p = &__so_xlib_export[1];
	while (*p) {
		char const *oname = (char const*) *p++;
//		{
//		struct DosLibrary * DOSBase = (struct DosLibrary *)OldOpenLibrary("dos.library");
//		Printf("%s==%s\n", name, oname);
//		Flush(Output());
//		CloseLibrary(&DOSBase->dl_lib);
//		}
		void *v = (void*) *p++;
		if (0 == strcmp(name, oname)) {
			*to = v;
			// mkstub's export wrappers load their a4 from the long before them
			if ((char *)v > &__export_stubs_start && (char *)v < &__export_stubs_end)
				*((ULONG *)v - 1) = a4;
			return 0;
		}
	}
	return name;
}

char const * __ResolveSymbols_c(long *p asm("a0"), struct Library *childLib asm("a6")) {
	char const * r = 0;
	while (!r && *p) {
		char const *name = (char const*) *p++;
		void **to = (void**) *p++;
		r = __so_xlib_init(name, to, (ULONG)childLib + A4_BIAS);
	}

	CacheClearU();
	return r;
}

extern void __initlibraries();
extern void __initcpp();

// the function table
const APTR __FuncTable__[] = { __LibOpen, __LibClose, __LibExpunge, NULL, __ResolveSymbols, (APTR) -1,
// link __initlibraries and __initcpp behind end marker^
		__initlibraries, __initcpp };

// the libraries init table
extern long __data_size;
const APTR __InitTab[4] = { (APTR) &__data_size, (APTR) &__FuncTable__[0], (APTR) NULL, (APTR) &__LibInit };

// that's what the library loader is looking for: the rom tag with references to the remaining data.
const struct Resident __RomTag = { RTC_MATCHWORD, (struct Resident*) &__RomTag, (struct Resident*) &__RomTag + 1,
RTF_AUTOINIT, 1,
NT_LIBRARY, 0, (char*) __libName,
(char*) __libName, // the linker will fix this!
(APTR) &__InitTab };

void __callfuncs(const int *q asm("a2"), unsigned short order asm("d2")) {
	for (;;) {
		const int *p = q;
		unsigned short curprio = __cleanupflag;
		unsigned short nextprio = -1;

		while (*p) {
			unsigned short prio = *((unsigned short*) p + 3) ^ order;

			// invoke
			if (prio == curprio)
				((void (*)(void)) *p)();

			// update next prio
			if (prio < nextprio && prio > curprio)
				nextprio = prio;

			p += 2;
		}
		if (nextprio == curprio)
			break;

		__cleanupflag = nextprio;
	}
}

// exit() in an init or exit function ends its list, and fails the open if
// it was the init list.  Anywhere else, a library has nothing to exit to.
void exit(int x) {
	(void) x;
	if (__exit_set)
		__builtin_longjmp(__exit_buf, 1);
	for (;;)
		Wait(0);
}

/* The vectors.  Each keeps the arguments exec passes in registers, saves
   the caller's a4 and loads the library's for the C function.  __LibOpen
   and __LibClose switch between the parent's data and an instance's.
   __restore_a4 is what gcc calls from the prologue of a __saveds function:
   it loads the a4 of the calling task's instance and keeps every other
   register, which may still hold arguments.  */
asm(".set A4_BIAS, " STR(A4_BIAS) "\n" R"asm(
	.text
	.even
	.globl	___LibInit, ___LibExpunge, ___LibOpen, ___LibClose
	.globl	___ResolveSymbols, ___restore_a4

| a0: segment list, d0: library, a6: SysBase
___LibInit:
	move.l	a4,-(sp)
	lea	___a4_init,a4
	bsr.w	___LibInit_c
	move.l	(sp)+,a4
	rts

| a6: the parent library
___LibExpunge:
	move.l	a4,-(sp)
	lea	___a4_init,a4
	bsr.w	___LibExpunge_c
	move.l	(sp)+,a4
	rts

| a6: the parent library
___LibOpen:
	move.l	a4,-(sp)
	lea	___a4_init,a4
	bsr.w	___LibOpen_find_c
	tst.l	d0
	bne.s	1f
	bsr.w	___LibOpen_new_c
	tst.l	d0
	beq.s	1f
	move.l	d0,a0
	lea	A4_BIAS(a0),a4
	bsr.w	___LibOpen_init_c
1:	move.l	(sp)+,a4
	rts

| a6: the instance
___LibClose:
	move.l	a4,-(sp)
	lea	A4_BIAS(a6),a4
	bsr.w	___LibClose_c
	tst.l	d0
	beq.s	1f
	lea	___a4_init,a4
	bsr.w	___LibClose_last_c
1:	move.l	(sp)+,a4
	rts

| a0: the program's symbol list, a6: its instance
___ResolveSymbols:
	move.l	a4,-(sp)
	lea	A4_BIAS(a6),a4
	bsr.w	___ResolveSymbols_c
	move.l	(sp)+,a4
	rts

___restore_a4:
	movem.l	d0-d1/a0-a1,-(sp)
	bsr.w	___find_a4
	tst.l	d0
	beq.s	1f
	move.l	d0,a4
1:	movem.l	(sp)+,d0-d1/a0-a1
	rts
)asm");
