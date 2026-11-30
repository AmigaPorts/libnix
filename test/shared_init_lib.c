/* A shared library for shared_init.c, built with init_shared.c: its init
   function calls exit() with -DINIT_EXIT, its exit function with
   -DEXIT_EXIT.  */

#include <stabs.h>
#include <stdlib.h>

/* mkstub's markers around the export wrappers: this library has none.  */
char __export_stubs_start, __export_stubs_end;

void shared_init_init(void)
{
#ifdef INIT_EXIT
	exit(1);
#endif
}
ADD2INIT(shared_init_init, -50);

void shared_init_exit(void)
{
#ifdef EXIT_EXIT
	exit(1);
#endif
}
ADD2EXIT(shared_init_exit, -50);
