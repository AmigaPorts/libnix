/* __markstack() when the task structure describes another stack, as when a
   Kickstart 1.3 Shell runs a command on a stack of its own: it must fill the
   stack sp is on, whose bounds the Shell passes at the entry sp, and leave
   the memory the task structure points at alone.  The exit code is the
   number of failures.  */

#include <stdio.h>
#include <exec/execbase.h>
#include <proto/exec.h>

void __markstack(void);

static unsigned long other_stack[16];

int main(void)
{
    struct Task *task = FindTask(nullptr);
    APTR lower = task->tc_SPLower;
    APTR upper = task->tc_SPUpper;
    int failures = 0;

    /* No library calls until the bounds are restored: volamos checks sp
       against them.  */
    task->tc_SPLower = other_stack;
    task->tc_SPUpper = other_stack + 16;
    __markstack();
    task->tc_SPLower = lower;
    task->tc_SPUpper = upper;

    /* Read before any call can overwrite it.  */
    register unsigned long *sp asm("sp");
    volatile unsigned long *probe = sp - 256;
    bool marked = *probe == (0xDEADBEEFUL ^ (unsigned long)probe);

    for (int i = 0; i < 16; i++) {
        if (other_stack[i] != 0) {
            printf("FAIL: other_stack[%d] = %08lx\n", i, other_stack[i]);
            failures++;
            break;
        }
    }

    if (!marked) {
        printf("FAIL: the stack at %p is not marked\n", (void *)probe);
        failures++;
    }
    return failures;
}
