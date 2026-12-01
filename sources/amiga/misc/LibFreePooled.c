#include "pool.h"

VOID LibFreePooled(APTR poolHeader, APTR memory, ULONG memSize)
{
  AsmFreePooled(poolHeader,memory,memSize,SysBase);
}
