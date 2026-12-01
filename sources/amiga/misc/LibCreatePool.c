#include "pool.h"

APTR LibCreatePool(ULONG requirements, ULONG puddleSize, ULONG threshSize)
{
  return AsmCreatePool(requirements,puddleSize,threshSize,SysBase);
}

VOID LibDeletePool(APTR poolHeader)
{
  AsmDeletePool(poolHeader,SysBase);
}
